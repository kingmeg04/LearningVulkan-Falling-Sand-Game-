#pragma once

#include <span>
#include <vector>

#include "VkCommon.h"

namespace zzpp {
namespace vk {

    class Context;

    struct Pipeline {
        VkPipeline       pipeline = VK_NULL_HANDLE;
        VkPipelineLayout layout   = VK_NULL_HANDLE;
        VkPipelineBindPoint bindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS;
    };

    class PipelineBuilder {
    public:
        explicit PipelineBuilder(Context&, VkPipelineCache cache = VK_NULL_HANDLE);

        PipelineBuilder& shaders(VkShaderModule vert, VkShaderModule frag);
        PipelineBuilder& vertexInput(const VkVertexInputBindingDescription&, std::span<const VkVertexInputAttributeDescription>);
        PipelineBuilder& noVertexInput();                          // fullscreen triangle, SSBO-driven sprites
        PipelineBuilder& topology(VkPrimitiveTopology);
        PipelineBuilder& cull(VkCullModeFlags, VkFrontFace = VK_FRONT_FACE_COUNTER_CLOCKWISE);
        PipelineBuilder& depth(bool test, bool write, VkCompareOp = VK_COMPARE_OP_LESS);
        PipelineBuilder& colorFormats(std::span<const VkFormat>);  // dynamic rendering
        PipelineBuilder& depthFormat(VkFormat);
        PipelineBuilder& blendNone(uint32_t attachment);           // per-attachment, for G-buffer
        PipelineBuilder& blendAlpha(uint32_t attachment);
        PipelineBuilder& specialization(const VkSpecializationInfo&);
        PipelineBuilder& layout(std::span<const VkDescriptorSetLayout>, std::span<const VkPushConstantRange> = {});

        Pipeline build();              // graphics; viewport/scissor dynamic, renderPass = NULL, pNext rendering info
        Pipeline buildCompute(VkShaderModule comp);

        static void destroy(Context&, Pipeline&);

    private:
        VkPipelineLayout createLayout();

        Context&         ctx_;
        VkPipelineCache  cache_ = VK_NULL_HANDLE;

        std::vector<VkSpecializationMapEntry> specEntries_;
        std::vector<uint8_t>                  specData_;
        bool                                  hasSpec_ = false;

        /* Variables used in PipelineBuilder constructor to assign ctx */

        // Shader stages
        VkShaderModule vert_ = VK_NULL_HANDLE, frag_ = VK_NULL_HANDLE;

        // Vertex input (owned storage, because the CreateInfo only holds pointers)
        std::vector<VkVertexInputBindingDescription>   bindings_;
        std::vector<VkVertexInputAttributeDescription> attributes_;

        // Fixed-function state
        VkPipelineInputAssemblyStateCreateInfo inputAssembly_{};
        VkPipelineRasterizationStateCreateInfo rasterizer_{};
        VkPipelineMultisampleStateCreateInfo   multisample_{};
        VkPipelineDepthStencilStateCreateInfo  depthStencil_{};

        // Per-attachment blend (one entry per color attachment)
        std::vector<VkPipelineColorBlendAttachmentState> blendAttachments_;

        // Dynamic rendering formats
        std::vector<VkFormat> colorFormats_;
        VkFormat depthFormat_ = VK_FORMAT_UNDEFINED;

        // Layout inputs
        std::vector<VkDescriptorSetLayout> setLayouts_;
        std::vector<VkPushConstantRange>   pushRanges_;
    };

} // vk
} // zzpp

