#include "Image.h"

#include "Context.h" // ctx.allocator() | ctx.device()

namespace zzpp {
namespace vk {

    namespace {
        constexpr VkAccessFlags2 kWriteMask =
            VK_ACCESS_2_SHADER_WRITE_BIT | VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT |
            VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT |
            VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT |
            VK_ACCESS_2_TRANSFER_WRITE_BIT | VK_ACCESS_2_MEMORY_WRITE_BIT;
    }

    void Image::transition(VkCommandBuffer cmd, VkImageLayout newLayout,
                       VkPipelineStageFlags2 dstStage, VkAccessFlags2 dstAccess) {
        // Read-after-read in the same layout needs no barrier
        if (layout == newLayout && !(access & kWriteMask)) {
            return;
        }

        VkImageMemoryBarrier2 b{};
        b.sType               = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2;
        b.srcStageMask        = stage;
        b.srcAccessMask       = access;
        b.dstStageMask        = dstStage;
        b.dstAccessMask       = dstAccess;
        b.oldLayout           = layout;
        b.newLayout           = newLayout;
        b.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
        b.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
        b.image               = image;
        b.subresourceRange    = { aspect, 0, mips, 0, 1 };

        VkDependencyInfo dep{};
        dep.sType                   = VK_STRUCTURE_TYPE_DEPENDENCY_INFO;
        dep.imageMemoryBarrierCount = 1;
        dep.pImageMemoryBarriers    = &b;
        vkCmdPipelineBarrier2(cmd, &dep);

        layout = newLayout;
        stage  = dstStage;
        access = dstAccess;
    }

    void Image::toColorAttachment(VkCommandBuffer cmd) {
        transition(cmd, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
                   VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
                   VK_ACCESS_2_COLOR_ATTACHMENT_READ_BIT | VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT);
    }

    void Image::toDepthAttachment(VkCommandBuffer cmd) {
        transition(cmd, VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL,
                   VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT |
                   VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT,
                   VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_READ_BIT |
                   VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT);
    }

    void Image::toShaderRead(VkCommandBuffer cmd) {
        transition(cmd, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
                   VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT | VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT,
                   VK_ACCESS_2_SHADER_SAMPLED_READ_BIT);
    }

    void Image::toTransferSrc(VkCommandBuffer cmd) {
        transition(cmd, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
                   VK_PIPELINE_STAGE_2_ALL_TRANSFER_BIT, VK_ACCESS_2_TRANSFER_READ_BIT);
    }

    void Image::toTransferDst(VkCommandBuffer cmd) {
        transition(cmd, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                   VK_PIPELINE_STAGE_2_ALL_TRANSFER_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT);
    }

    void Image::toStorage(VkCommandBuffer cmd) {
        transition(cmd, VK_IMAGE_LAYOUT_GENERAL,
                   VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT,
                   VK_ACCESS_2_SHADER_STORAGE_READ_BIT | VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT);
    }

    void Image::toPresent(VkCommandBuffer cmd) {
        transition(cmd, VK_IMAGE_LAYOUT_PRESENT_SRC_KHR,
                   VK_PIPELINE_STAGE_2_NONE, VK_ACCESS_2_NONE);
    }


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