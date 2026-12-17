#pragma once

#include "Buffer.h"
#include "Image.h"

namespace zzpp {
namespace vk {

    // Tracked version: the source state comes from the image itself
    void transitionImage(VkCommandBuffer, Image&, VkImageLayout newLayout,
                         VkPipelineStageFlags2 dstStage, VkAccessFlags2 dstAccess);

    // Raw version (swapchain images, or anything without tracked state)
    void transitionImage(VkCommandBuffer, VkImage, VkImageAspectFlags,
                         VkImageLayout oldLayout, VkImageLayout newLayout,
                         VkPipelineStageFlags2 srcStage, VkAccessFlags2 srcAccess,
                         VkPipelineStageFlags2 dstStage, VkAccessFlags2 dstAccess,
                         uint32_t mips = 1);

    // Convenience wrappers with the common stage/access pairs baked in
    void toColorAttachment(VkCommandBuffer, Image&);
    void toDepthAttachment(VkCommandBuffer, Image&);
    void toShaderRead(VkCommandBuffer, Image&, VkPipelineStageFlags2 consumerStage /* FRAGMENT or COMPUTE */);
    void toStorageWrite(VkCommandBuffer, Image&);    // compute output
    void toTransferDst(VkCommandBuffer, Image&);
    void toPresent(VkCommandBuffer, VkImage);        // swapchain

    // Buffer barrier (compute output -> vertex/fragment read)
    void bufferBarrier(VkCommandBuffer, const Buffer&,
                       VkPipelineStageFlags2 src, VkAccessFlags2 srcAccess,
                       VkPipelineStageFlags2 dst, VkAccessFlags2 dstAccess);

} // vk
} // zzpp

