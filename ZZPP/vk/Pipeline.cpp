#include "Pipeline.h"

#include "Context.h"
#include "../core/Common.h"     // ZZPP_ASSERT

namespace zzpp {
namespace vk {

    namespace {
        bool hasStencil(VkFormat f) {
            return f == VK_FORMAT_D32_SFLOAT_S8_UINT || f == VK_FORMAT_D24_UNORM_S8_UINT ||
                   f == VK_FORMAT_D16_UNORM_S8_UINT  || f == VK_FORMAT_S8_UINT;
        }
    }

    PipelineBuilder::PipelineBuilder(Context& ctx, VkPipelineCache cache) : ctx_(ctx), cache_(cache) {
        inputAssembly_.sType    = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO;
        inputAssembly_.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;

        rasterizer_.sType       = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO;
        rasterizer_.polygonMode = VK_POLYGON_MODE_FILL;
        rasterizer_.cullMode    = VK_CULL_MODE_BACK_BIT;
        rasterizer_.frontFace   = VK_FRONT_FACE_COUNTER_CLOCKWISE;
        rasterizer_.lineWidth   = 1.0f;

        multisample_.sType                = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO;
        multisample_.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;

        depthStencil_.sType          = VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO;
        depthStencil_.depthCompareOp = VK_COMPARE_OP_LESS;   // test/write stay off until depth() is called
    }

    PipelineBuilder& PipelineBuilder::shaders(VkShaderModule vert, VkShaderModule frag) {
        vert_ = vert;
        frag_ = frag;
        return *this;
    }

    PipelineBuilder& PipelineBuilder::vertexInput(const VkVertexInputBindingDescription& bind,
                                                  std::span<const VkVertexInputAttributeDescription> attr) {
        bindings_.push_back(bind);
        attributes_.insert(attributes_.end(), attr.begin(), attr.end());
        return *this;
    }

    PipelineBuilder& PipelineBuilder::noVertexInput() {
        bindings_.clear();
        attributes_.clear();
        return *this;
    }

    PipelineBuilder& PipelineBuilder::topology(VkPrimitiveTopology t) {
        inputAssembly_.topology = t;
        return *this;
    }

    PipelineBuilder& PipelineBuilder::cull(VkCullModeFlags f, VkFrontFace face) {
        rasterizer_.cullMode  = f;
        rasterizer_.frontFace = face;
        return *this;
    }

    PipelineBuilder& PipelineBuilder::depth(bool test, bool write, VkCompareOp op) {
        depthStencil_.depthTestEnable  = test  ? VK_TRUE : VK_FALSE;
        depthStencil_.depthWriteEnable = write ? VK_TRUE : VK_FALSE;
        depthStencil_.depthCompareOp   = op;
        return *this;
    }

    PipelineBuilder& PipelineBuilder::colorFormats(std::span<const VkFormat> f) {
        colorFormats_.assign(f.begin(), f.end());
        blendAttachments_.assign(f.size(), {});
        for (auto& b : blendAttachments_) {
            b.colorWriteMask = VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT |
                               VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT;
            b.blendEnable = VK_FALSE;
        }
        return *this;
    }

    PipelineBuilder& PipelineBuilder::depthFormat(VkFormat f) {
        depthFormat_ = f;
        return *this;
    }

    PipelineBuilder& PipelineBuilder::blendNone(uint32_t attachment) {
        ZZPP_ASSERT(attachment < blendAttachments_.size(), "blendNone: call colorFormats() first");
        auto& b = blendAttachments_[attachment];
        b = {};
        b.colorWriteMask = VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT |
                           VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT;
        b.blendEnable    = VK_FALSE;
        return *this;
    }

    PipelineBuilder& PipelineBuilder::blendAlpha(uint32_t attachment) {
        ZZPP_ASSERT(attachment < blendAttachments_.size(), "blendAlpha: call colorFormats() first");
        auto& b = blendAttachments_[attachment];
        b.blendEnable         = VK_TRUE;
        b.srcColorBlendFactor = VK_BLEND_FACTOR_SRC_ALPHA;
        b.dstColorBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
        b.colorBlendOp        = VK_BLEND_OP_ADD;
        b.srcAlphaBlendFactor = VK_BLEND_FACTOR_ONE;
        b.dstAlphaBlendFactor = VK_BLEND_FACTOR_ZERO;
        b.alphaBlendOp        = VK_BLEND_OP_ADD;
        return *this;
    }

    PipelineBuilder& PipelineBuilder::specialization(const VkSpecializationInfo& s) {
        // Copy everything: the caller's pointers may be gone by build()
        specEntries_.assign(s.pMapEntries, s.pMapEntries + s.mapEntryCount);
        const auto* bytes = static_cast<const uint8_t*>(s.pData);
        specData_.assign(bytes, bytes + s.dataSize);
        hasSpec_ = true;
        return *this;
    }

    PipelineBuilder& PipelineBuilder::layout(std::span<const VkDescriptorSetLayout> sets,
                                             std::span<const VkPushConstantRange> push) {
        setLayouts_.assign(sets.begin(), sets.end());
        pushRanges_.assign(push.begin(), push.end());
        return *this;
    }

    VkPipelineLayout PipelineBuilder::createLayout() {
        VkPipelineLayoutCreateInfo ci{VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO};
        ci.setLayoutCount         = static_cast<uint32_t>(setLayouts_.size());
        ci.pSetLayouts            = setLayouts_.data();
        ci.pushConstantRangeCount = static_cast<uint32_t>(pushRanges_.size());
        ci.pPushConstantRanges    = pushRanges_.data();

        VkPipelineLayout layout = VK_NULL_HANDLE;
        VK_CHECK(vkCreatePipelineLayout(ctx_.device(), &ci, nullptr, &layout));
        return layout;
    }

    Pipeline PipelineBuilder::build() {
        ZZPP_ASSERT(vert_ != VK_NULL_HANDLE && frag_ != VK_NULL_HANDLE, "build: call shaders() first");
        VkDevice dev = ctx_.device();

        // Specialization: a local so its pointers are valid for this call
        VkSpecializationInfo spec{};
        if (hasSpec_) {
            spec.mapEntryCount = static_cast<uint32_t>(specEntries_.size());
            spec.pMapEntries   = specEntries_.data();
            spec.dataSize      = specData_.size();
            spec.pData         = specData_.data();
        }
        const VkSpecializationInfo* pSpec = hasSpec_ ? &spec : nullptr;

        VkPipelineShaderStageCreateInfo stages[2]{};
        stages[0] = { VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, nullptr, 0,
                      VK_SHADER_STAGE_VERTEX_BIT,   vert_, "main", pSpec };
        stages[1] = { VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, nullptr, 0,
                      VK_SHADER_STAGE_FRAGMENT_BIT, frag_, "main", pSpec };

        VkPipelineVertexInputStateCreateInfo vertexInput{VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO};
        vertexInput.vertexBindingDescriptionCount   = static_cast<uint32_t>(bindings_.size());
        vertexInput.pVertexBindingDescriptions      = bindings_.data();
        vertexInput.vertexAttributeDescriptionCount = static_cast<uint32_t>(attributes_.size());
        vertexInput.pVertexAttributeDescriptions    = attributes_.data();

        VkPipelineViewportStateCreateInfo viewport{VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO};
        viewport.viewportCount = 1;
        viewport.scissorCount  = 1;

        const VkDynamicState dyn[] = { VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR };
        VkPipelineDynamicStateCreateInfo dynamic{VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO};
        dynamic.dynamicStateCount = 2;
        dynamic.pDynamicStates    = dyn;

        VkPipelineColorBlendStateCreateInfo blend{VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO};
        blend.attachmentCount = static_cast<uint32_t>(blendAttachments_.size());
        blend.pAttachments    = blendAttachments_.data();

        VkPipelineRenderingCreateInfo rendering{VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO};
        rendering.colorAttachmentCount    = static_cast<uint32_t>(colorFormats_.size());
        rendering.pColorAttachmentFormats = colorFormats_.data();
        rendering.depthAttachmentFormat   = depthFormat_;
        rendering.stencilAttachmentFormat = hasStencil(depthFormat_) ? depthFormat_ : VK_FORMAT_UNDEFINED;

        VkPipelineLayout layout = createLayout();

        VkGraphicsPipelineCreateInfo info{VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO};
        info.pNext               = &rendering;
        info.stageCount          = 2;
        info.pStages             = stages;
        info.pVertexInputState   = &vertexInput;
        info.pInputAssemblyState = &inputAssembly_;
        info.pViewportState      = &viewport;
        info.pRasterizationState = &rasterizer_;
        info.pMultisampleState   = &multisample_;
        info.pDepthStencilState  = &depthStencil_;
        info.pColorBlendState    = &blend;
        info.pDynamicState       = &dynamic;
        info.layout              = layout;
        info.renderPass          = VK_NULL_HANDLE;
        info.subpass             = 0;
        info.basePipelineIndex   = -1;

        Pipeline out{};
        out.layout    = layout;
        out.bindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS;

        VkResult r = vkCreateGraphicsPipelines(dev, cache_, 1, &info, nullptr, &out.pipeline);
        if (r != VK_SUCCESS) {
            vkDestroyPipelineLayout(dev, layout, nullptr);     // don't leak on failure
            throw std::runtime_error("failed to create graphics pipeline!");
        }
        return out;
    }

    Pipeline PipelineBuilder::buildCompute(VkShaderModule comp) {
        ZZPP_ASSERT(comp != VK_NULL_HANDLE, "buildCompute: null shader module");
        VkDevice dev = ctx_.device();

        VkSpecializationInfo spec{};
        if (hasSpec_) {
            spec.mapEntryCount = static_cast<uint32_t>(specEntries_.size());
            spec.pMapEntries   = specEntries_.data();
            spec.dataSize      = specData_.size();
            spec.pData         = specData_.data();
        }

        VkPipelineLayout layout = createLayout();

        VkComputePipelineCreateInfo info{VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO};
        info.stage = { VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, nullptr, 0,
                       VK_SHADER_STAGE_COMPUTE_BIT, comp, "main", hasSpec_ ? &spec : nullptr };
        info.layout            = layout;
        info.basePipelineIndex = -1;

        Pipeline out{};
        out.layout    = layout;
        out.bindPoint = VK_PIPELINE_BIND_POINT_COMPUTE;

        VkResult r = vkCreateComputePipelines(dev, cache_, 1, &info, nullptr, &out.pipeline);
        if (r != VK_SUCCESS) {
            vkDestroyPipelineLayout(dev, layout, nullptr);
            throw std::runtime_error("failed to create compute pipeline!");
        }
        return out;
    }

    void PipelineBuilder::destroy(Context& ctx, Pipeline& p) {
        vkDestroyPipeline(ctx.device(), p.pipeline, nullptr);          // null handles are legal
        vkDestroyPipelineLayout(ctx.device(), p.layout, nullptr);
        p = {};
    }

} // vk
} // zzpp