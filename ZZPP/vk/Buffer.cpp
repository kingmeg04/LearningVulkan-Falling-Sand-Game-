#include "Buffer.h"

#include "Context.h"          // ctx.allocator(), ctx.immediateSubmit()

namespace zzpp {
namespace vk {

    Buffer createBuffer(Context& ctx, VkDeviceSize size, VkBufferUsageFlags usage, VmaMemoryUsage memUsage, bool persistentlyMapped) {
        ZZPP_ASSERT(size > 0, "createBuffer: size must be non-zero");

        VkBufferCreateInfo bufferInfo{VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO};
        bufferInfo.size        = size;
        bufferInfo.usage       = usage;
        bufferInfo.sharingMode = VK_SHARING_MODE_EXCLUSIVE;

        VmaAllocationCreateInfo allocCreateInfo{};
        allocCreateInfo.usage = memUsage;
        if (persistentlyMapped)
            allocCreateInfo.flags = VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT |
                                    VMA_ALLOCATION_CREATE_MAPPED_BIT;

        Buffer b;
        VmaAllocationInfo allocInfo{};
        VK_CHECK(vmaCreateBuffer(ctx.allocator(), &bufferInfo, &allocCreateInfo,
                                 &b.buffer, &b.alloc, &allocInfo));
        b.mapped = persistentlyMapped ? allocInfo.pMappedData : nullptr;
        b.size   = size;
        return b;
    }

    Buffer createDeviceLocalBuffer(Context& ctx, const void* data, VkDeviceSize size, VkBufferUsageFlags usage) {
        ZZPP_ASSERT(data != nullptr, "createDeviceLocalBuffer: null data");

        Buffer staging = createBuffer(ctx, size, VK_BUFFER_USAGE_TRANSFER_SRC_BIT,
                                      VMA_MEMORY_USAGE_AUTO, true);
        ZZPP_ASSERT(staging.mapped != nullptr, "staging buffer is not mapped");

        std::memcpy(staging.mapped, data, size);
        VK_CHECK(vmaFlushAllocation(ctx.allocator(), staging.alloc, 0, VK_WHOLE_SIZE));

        Buffer deviceBuffer = createBuffer(ctx, size, usage | VK_BUFFER_USAGE_TRANSFER_DST_BIT,
                                           VMA_MEMORY_USAGE_AUTO, false);

        try {
            ctx.immediateSubmit([&](VkCommandBuffer cmd) {
                VkBufferCopy region{0, 0, size};
                vkCmdCopyBuffer(cmd, staging.buffer, deviceBuffer.buffer, 1, &region);
            });
        } catch (...) {
            destroyBuffer(ctx, staging);          // don't leak either buffer on failure
            destroyBuffer(ctx, deviceBuffer);
            throw;
        }

        destroyBuffer(ctx, staging);
        return deviceBuffer;
    }

    void destroyBuffer(Context& ctx, Buffer& b) {
        if (b.buffer != VK_NULL_HANDLE || b.alloc != nullptr)
            vmaDestroyBuffer(ctx.allocator(), b.buffer, b.alloc);
        b = {};
    }

} // vk
} // zzpp