#pragma once

#include "VkCommon.h"

namespace zzpp {
namespace vk {

    class Context;

    struct Buffer {
        VkBuffer       buffer = VK_NULL_HANDLE;
        VmaAllocation  alloc  = nullptr;
        void*          mapped = nullptr;      // non-null if created persistently mapped
        VkDeviceSize   size   = 0;
    };

    Buffer createBuffer(Context&, VkDeviceSize size,
                        VkBufferUsageFlags usage, VmaMemoryUsage memUsage,
                        bool persistentlyMapped = false);

    // Staging + copy via ctx.immediateSubmit. Returns a GPU-only buffer.
    Buffer createDeviceLocalBuffer(Context&, const void* data, VkDeviceSize size, VkBufferUsageFlags usage);

    void destroyBuffer(Context&, Buffer&);

} // vk
} // zzpp

