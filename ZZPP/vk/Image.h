#pragma once

#include "VkCommon.h"

namespace zzpp {
namespace vk {

    class Context;

    struct Image {
        VkImage        image  = VK_NULL_HANDLE;
        VmaAllocation  alloc  = nullptr;
        VkImageView    view   = VK_NULL_HANDLE;
        VkFormat       format = VK_FORMAT_UNDEFINED;
        VkExtent2D     extent{};
        uint32_t       mips   = 1;
        VkImageAspectFlags aspect = VK_IMAGE_ASPECT_COLOR_BIT;
        // Tracked state, used by Barrier helpers
        VkImageLayout          layout = VK_IMAGE_LAYOUT_UNDEFINED;
        VkPipelineStageFlags2  stage  = VK_PIPELINE_STAGE_2_NONE;
        VkAccessFlags2         access = VK_ACCESS_2_NONE;

        // Generic transition. Source half comes from the tracked state.
        void transition(VkCommandBuffer cmd, VkImageLayout newLayout,
                        VkPipelineStageFlags2 dstStage, VkAccessFlags2 dstAccess);

        // Convenience wrappers
        void toColorAttachment(VkCommandBuffer cmd);
        void toDepthAttachment(VkCommandBuffer cmd);
        void toShaderRead     (VkCommandBuffer cmd);
        void toTransferSrc    (VkCommandBuffer cmd);
        void toTransferDst    (VkCommandBuffer cmd);
        void toStorage        (VkCommandBuffer cmd);   // GENERAL, for compute
        void toPresent        (VkCommandBuffer cmd);   // swapchain images only

        // Forget the contents (layout becomes UNDEFINED).
        // Call after acquiring a swapchain image, or before a full overwrite.
        void invalidate() {
            layout = VK_IMAGE_LAYOUT_UNDEFINED;
            stage  = VK_PIPELINE_STAGE_2_NONE;
            access = VK_ACCESS_2_NONE;
        }
    };

    struct ImageDesc {
        VkExtent2D extent;
        VkFormat format;
        VkImageUsageFlags usage;
        uint32_t mips = 1;
        VkImageAspectFlags aspect = VK_IMAGE_ASPECT_COLOR_BIT;
    };

    Image createImage(Context&, const ImageDesc&);               // image + VMA alloc + view
    VkImageView createImageView(VkDevice, VkImage, VkFormat, VkImageAspectFlags, uint32_t mips);
    void destroyImage(Context&, Image&);

    void copyBufferToImage(VkCommandBuffer, VkBuffer, Image&, VkExtent2D);   // assumes TRANSFER_DST layout

} // vk
} // zzpp


