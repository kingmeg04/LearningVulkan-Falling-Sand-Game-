#pragma once

#include <deque>
#include <span>
#include <vector>

#include "VkCommon.h"
#include "Buffer.h"

namespace zzpp {
namespace vk {

    class Context;

    class DescriptorLayoutBuilder {
    public:
        DescriptorLayoutBuilder& add(uint32_t binding, VkDescriptorType, VkShaderStageFlags,
                                     uint32_t count = 1, VkDescriptorBindingFlags = 0);  // for bindless arrays
        VkDescriptorSetLayout build(Context&, VkDescriptorSetLayoutCreateFlags = 0);
    private:
        std::vector<VkDescriptorSetLayoutBinding> bindings_;
        std::vector<VkDescriptorBindingFlags> flags_;
    };

    class DescriptorPool {
    public:
        DescriptorPool(Context&, uint32_t maxSets,
                       std::span<const VkDescriptorPoolSize>, VkDescriptorPoolCreateFlags = 0);   // UPDATE_AFTER_BIND for the texture array
        ~DescriptorPool();

        VkDescriptorSet allocate(VkDescriptorSetLayout, uint32_t variableCount = 0);

        void reset();
    private:
        Context& ctx_; VkDescriptorPool pool_;
    };

    class DescriptorWriter {
    public:
        DescriptorWriter& buffer(uint32_t binding, const Buffer&, VkDeviceSize range,
                                 VkDescriptorType, VkDeviceSize offset = 0);

        DescriptorWriter& image(uint32_t binding,
                                VkImageView, VkSampler,
                                VkImageLayout, VkDescriptorType, uint32_t arrayElement = 0);

        void update(Context&, VkDescriptorSet);
    private:
        std::deque<VkDescriptorBufferInfo> bufferInfos_;   // deque keeps pointers stable
        std::deque<VkDescriptorImageInfo>  imageInfos_;
        std::vector<VkWriteDescriptorSet>  writes_;
    };

} // vk
} // zzpp

