#include "Descriptors.h"

#include "Context.h" // ctx.allocator() | ctx.device()

namespace zzpp {
namespace vk {
    DescriptorLayoutBuilder& DescriptorLayoutBuilder::add(uint32_t binding, VkDescriptorType type, VkShaderStageFlags shaderFlags, uint32_t count, VkDescriptorBindingFlags bindingFlags) {
        VkDescriptorSetLayoutBinding layoutBinding = {};
        layoutBinding.binding = binding;
        layoutBinding.descriptorType = type;
        layoutBinding.descriptorCount = count;
        layoutBinding.stageFlags = shaderFlags;

        bindings_.push_back(layoutBinding);
        flags_.push_back(bindingFlags);

        return *this;
    }
    VkDescriptorSetLayout DescriptorLayoutBuilder::build(Context& ctx, VkDescriptorSetLayoutCreateFlags flags) {
        bool hasBindingFlags = false;
        for (VkDescriptorBindingFlags f : flags_) {
            if (f != 0) {
                hasBindingFlags = true;
                break;
            }
        }

        VkDescriptorSetLayoutBindingFlagsCreateInfo bindingFlagsInfo{
            VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_BINDING_FLAGS_CREATE_INFO
        };
        if (hasBindingFlags) {
            bindingFlagsInfo.bindingCount  = static_cast<uint32_t>(flags_.size());
            bindingFlagsInfo.pBindingFlags = flags_.data();
        }
        VkDescriptorSetLayoutCreateInfo info{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO};
        info.pNext        = hasBindingFlags ? &bindingFlagsInfo : nullptr;
        info.flags        = flags;
        info.bindingCount = static_cast<uint32_t>(bindings_.size());
        info.pBindings    = bindings_.data();

        VkDescriptorSetLayout layout = VK_NULL_HANDLE;
        VK_CHECK(vkCreateDescriptorSetLayout(ctx.device(), &info, nullptr, &layout)); // or your VK_CHECK macro
        return layout;
    }

    DescriptorPool::DescriptorPool(Context& ctx, uint32_t maxSets, std::span<const VkDescriptorPoolSize> poolSizes, VkDescriptorPoolCreateFlags flags) : ctx_(ctx) {
        VkDescriptorPoolCreateInfo ci{VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO};
        ci.flags         = flags;                       // was missing
        ci.maxSets       = maxSets;
        ci.poolSizeCount = static_cast<uint32_t>(poolSizes.size());
        ci.pPoolSizes    = poolSizes.data();
        VK_CHECK(vkCreateDescriptorPool(ctx_.device(), &ci, nullptr, &pool_));
    }

    VkDescriptorSet DescriptorPool::allocate(VkDescriptorSetLayout layout, uint32_t variableCount) {
        VkDescriptorSetVariableDescriptorCountAllocateInfo varInfo{
            VK_STRUCTURE_TYPE_DESCRIPTOR_SET_VARIABLE_DESCRIPTOR_COUNT_ALLOCATE_INFO};
        varInfo.descriptorSetCount = 1;
        varInfo.pDescriptorCounts  = &variableCount;

        VkDescriptorSetAllocateInfo ai{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO};
        ai.pNext              = variableCount ? &varInfo : nullptr;
        ai.descriptorPool     = pool_;
        ai.descriptorSetCount = 1;
        ai.pSetLayouts        = &layout;

        VkDescriptorSet set = VK_NULL_HANDLE;
        VK_CHECK(vkAllocateDescriptorSets(ctx_.device(), &ai, &set));
        return set;
    }

    void DescriptorPool::reset() {
        VK_CHECK(vkResetDescriptorPool(ctx_.device(), pool_, 0));
    }

    DescriptorWriter& DescriptorWriter::buffer(uint32_t binding, const Buffer& buf, VkDeviceSize range, VkDescriptorType type, VkDeviceSize offset) {
        VkDescriptorBufferInfo& info = bufferInfos_.emplace_back();
        info.buffer = buf.buffer;
        info.offset = offset;
        info.range  = range;

        VkWriteDescriptorSet w{VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET};
        w.dstBinding      = binding;
        w.dstArrayElement = 0;
        w.descriptorCount = 1;
        w.descriptorType  = type;
        w.pBufferInfo     = &info;           // stable address, thanks to the deque
        // w.dstSet is filled in update(), once the set is known
        writes_.push_back(w);
        return *this;
    }

    DescriptorWriter& DescriptorWriter::image(uint32_t binding, VkImageView view, VkSampler sampler, VkImageLayout layout, VkDescriptorType type, uint32_t arrayElement) {
        VkDescriptorImageInfo& info = imageInfos_.emplace_back();
        info.imageView   = view;
        info.sampler     = sampler;
        info.imageLayout = layout;

        VkWriteDescriptorSet w{VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET};
        w.dstBinding      = binding;
        w.dstArrayElement = arrayElement;    // index into the bindless texture array
        w.descriptorCount = 1;
        w.descriptorType  = type;
        w.pImageInfo      = &info;
        writes_.push_back(w);
        return *this;
    }

    void DescriptorWriter::update(Context& ctx, VkDescriptorSet set) {
        for (VkWriteDescriptorSet& w : writes_) w.dstSet = set;
        vkUpdateDescriptorSets(ctx.device(), static_cast<uint32_t>(writes_.size()), writes_.data(), 0, nullptr);
        writes_.clear();
        bufferInfos_.clear();
        imageInfos_.clear();
    }


} // vk
} // zzpp