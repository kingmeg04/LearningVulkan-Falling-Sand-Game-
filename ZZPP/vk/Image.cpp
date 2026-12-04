#include "Image.h"

#include "Context.h" // ctx.allocator() | ctx.device()

namespace zzpp {
namespace vk {
    Image createImage(Context& ctx, const ImageDesc& desc) {
        Image img;
        img.format = desc.format;
        img.extent = desc.extent;
        img.mips   = desc.mips;
        img.aspect = desc.aspect;

        VkImageCreateInfo ii{VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO};
        ii.imageType     = VK_IMAGE_TYPE_2D;
        ii.format        = desc.format;
        ii.extent        = {desc.extent.width, desc.extent.height, 1};
        ii.mipLevels     = desc.mips;
        ii.arrayLayers   = 1;
        ii.samples       = VK_SAMPLE_COUNT_1_BIT;
        ii.tiling        = VK_IMAGE_TILING_OPTIMAL;
        ii.usage         = desc.usage;
        ii.sharingMode   = VK_SHARING_MODE_EXCLUSIVE;
        ii.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;

        VmaAllocationCreateInfo ai{};
        ai.usage = VMA_MEMORY_USAGE_AUTO_PREFER_DEVICE;   // device-local

        // Fills img.image and img.alloc
        VK_CHECK(vmaCreateImage(ctx.allocator(), &ii, &ai, &img.image, &img.alloc, nullptr));

        img.view = createImageView(ctx.device(), img.image, desc.format, desc.aspect, desc.mips);
        return img;
    }

    VkImageView createImageView(VkDevice device, VkImage img, VkFormat format, VkImageAspectFlags flags, uint32_t mips) {
        VkImageViewCreateInfo viewInfo{};
        viewInfo.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
        viewInfo.image = img;
        viewInfo.viewType = VK_IMAGE_VIEW_TYPE_2D;
        viewInfo.format = format;
        viewInfo.subresourceRange.aspectMask = flags;
        viewInfo.subresourceRange.baseMipLevel = 0;
        viewInfo.subresourceRange.levelCount = mips;
        viewInfo.subresourceRange.baseArrayLayer = 0;
        viewInfo.subresourceRange.layerCount = 1;

        VkImageView imageView;
        VK_CHECK(vkCreateImageView(device, &viewInfo, nullptr, &imageView));

        return imageView;
    }


    void destroyImage(Context& ctx, Image& img) {
        vkDestroyImageView(ctx.device(), img.view, nullptr);
        vmaDestroyImage(ctx.allocator(), img.image, img.alloc);   // frees image + memory together
        img = {};
    }

    void copyBufferToImage(VkCommandBuffer cmdBuf, VkBuffer buf, Image& img, VkExtent2D ext) {
        // Specify which part of the buffer is copied to which part of the image using VkBufferImageCopy struct
        VkBufferImageCopy region{};
        region.bufferOffset = 0;
        region.bufferRowLength = 0;
        region.bufferImageHeight = 0;

        region.imageSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
        region.imageSubresource.mipLevel = 0;
        region.imageSubresource.baseArrayLayer = 0;
        region.imageSubresource.layerCount = 1;

        region.imageOffset = {0, 0, 0};
        region.imageExtent = {
            ext.width,
            ext.height,
            1
        };

        // Enqueue the copy command
        vkCmdCopyBufferToImage(
            cmdBuf,
            buf,
            img.image,
            VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
            1,
            &region
        );
    }
} // vk
} // zzpp