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


