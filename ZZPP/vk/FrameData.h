#pragma once

#include "Buffer.h"
#include "DeletionQueue.h"

namespace zzpp {
namespace vk {

    struct FrameData {
        VkCommandPool   pool;              // one pool per frame, reset each frame
        VkCommandBuffer cmd;
        VkSemaphore     imageAvailable;
        VkFence         inFlight;          // created SIGNALED
        Buffer          ring;              // persistently mapped per-frame upload buffer (sprites, lights, UBO data)
        VkDeviceSize    ringHead = 0;      // bump allocator offset, reset at frame start
        VkDescriptorSet globalSet;         // set 0: camera, lights, time
        DeletionQueue   deletions;         // optional: things to free once this frame's fence signals
    };

} // vk
} // zzpp


