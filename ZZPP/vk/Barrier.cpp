#include "Barrier.h"

namespace zzpp {
namespace vk {

    namespace {

        constexpr VkAccessFlags2 kWriteAccess =
            VK_ACCESS_2_SHADER_WRITE_BIT | VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT |
            VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT | VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT |
            VK_ACCESS_2_TRANSFER_WRITE_BIT | VK_ACCESS_2_MEMORY_WRITE_BIT;

        bool hasStencil(VkFormat f) {
            return f == VK_FORMAT_D32_SFLOAT_S8_UINT || f == VK_FORMAT_D24_UNORM_S8_UINT ||
                   f == VK_FORMAT_D16_UNORM_S8_UINT;
        }

        VkImageAspectFlags barrierAspect(const Image& img) {
            VkImageAspectFlags a = img.aspect;
            if ((a & VK_IMAGE_ASPECT_DEPTH_BIT) && hasStencil(img.format))
                a |= VK_IMAGE_ASPECT_STENCIL_BIT;     // barriers on combined formats need both
            return a;
        }

        void submit(VkCommandBuffer cmd, const VkImageMemoryBarrier2& b) {
            VkDependencyInfo dep{VK_STRUCTURE_TYPE_DEPENDENCY_INFO};
            dep.imageMemoryBarrierCount = 1;
            dep.pImageMemoryBarriers    = &b;
            vkCmdPipelineBarrier2(cmd, &dep);
        }

    } // anonymous


    void transitionImage(VkCommandBuffer cmd, VkImage image, VkImageAspectFlags aspect, VkImageLayout oldLayout, VkImageLayout newLayout, VkPipelineStageFlags2 srcStage, VkAccessFlags2 srcAccess, VkPipelineStageFlags2 dstStage, VkAccessFlags2 dstAccess, uint32_t mips) {
        VkImageMemoryBarrier2 b{VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2};
        b.srcStageMask        = srcStage;
        b.srcAccessMask       = srcAccess;
        b.dstStageMask        = dstStage;
        b.dstAccessMask       = dstAccess;
        b.oldLayout           = oldLayout;
        b.newLayout           = newLayout;
        b.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
        b.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
        b.image               = image;
        b.subresourceRange    = {aspect, 0, mips, 0, 1};
        submit(cmd, b);
    }


    void transitionImage(VkCommandBuffer cmd, Image& img, VkImageLayout newLayout, VkPipelineStageFlags2 dstStage, VkAccessFlags2 dstAccess) {
        // Same layout and nothing is written on either side: no hazard, so no barrier.
        // Accumulate the state so a later transition still waits for these reads.
        const bool sameLayout   = img.layout == newLayout;
        const bool bothReadOnly = !(img.access & kWriteAccess) && !(dstAccess & kWriteAccess);
        if (sameLayout && bothReadOnly) {
            img.stage  |= dstStage;
            img.access |= dstAccess;
            return;
        }

        transitionImage(cmd, img.image, barrierAspect(img), img.layout, newLayout,
                        img.stage, img.access, dstStage, dstAccess, img.mips);

        img.layout = newLayout;       // record the new state
        img.stage  = dstStage;
        img.access = dstAccess;
    }

    void toColorAttachment(VkCommandBuffer cmd, Image& img) {
        transitionImage(cmd, img, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
                        VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
                        VK_ACCESS_2_COLOR_ATTACHMENT_READ_BIT | VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT);
    }

    void toDepthAttachment(VkCommandBuffer cmd, Image& img) {
        transitionImage(cmd, img, VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL,
                        VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT,
                        VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_READ_BIT | VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT);
    }

    void toShaderRead(VkCommandBuffer cmd, Image& img, VkPipelineStageFlags2 consumerStage) {
        transitionImage(cmd, img, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
                        consumerStage, VK_ACCESS_2_SHADER_SAMPLED_READ_BIT);
    }

    void toStorageWrite(VkCommandBuffer cmd, Image& img) {
        transitionImage(cmd, img, VK_IMAGE_LAYOUT_GENERAL,
                        VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT,
                        VK_ACCESS_2_SHADER_STORAGE_READ_BIT | VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT);
    }

    void toTransferDst(VkCommandBuffer cmd, Image& img) {
        transitionImage(cmd, img, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                        VK_PIPELINE_STAGE_2_ALL_TRANSFER_BIT,
                        VK_ACCESS_2_TRANSFER_WRITE_BIT);
    }

    // Swapchain: acquired image (UNDEFINED) -> attachment. The source stage must match the
    // stage the submit waits on imageAvailable at (COLOR_ATTACHMENT_OUTPUT).
    void toColorAttachment(VkCommandBuffer cmd, VkImage img) {
        transitionImage(cmd, img, VK_IMAGE_ASPECT_COLOR_BIT,
                        VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
                        VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT, VK_ACCESS_2_NONE,
                        VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
                        VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT, 1);
    }

    void toPresent(VkCommandBuffer cmd, VkImage img) {
        transitionImage(cmd, img, VK_IMAGE_ASPECT_COLOR_BIT,
                        VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_IMAGE_LAYOUT_PRESENT_SRC_KHR,
                        VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT, VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT,
                        VK_PIPELINE_STAGE_2_NONE, VK_ACCESS_2_NONE, 1);   // the present semaphore covers visibility
    }

    void bufferBarrier(VkCommandBuffer cmd, const Buffer& buf,
                       VkPipelineStageFlags2 src, VkAccessFlags2 srcAccess,
                       VkPipelineStageFlags2 dst, VkAccessFlags2 dstAccess) {
        VkBufferMemoryBarrier2 b{VK_STRUCTURE_TYPE_BUFFER_MEMORY_BARRIER_2};
        b.srcStageMask        = src;
        b.srcAccessMask       = srcAccess;
        b.dstStageMask        = dst;
        b.dstAccessMask       = dstAccess;
        b.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
        b.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
        b.buffer              = buf.buffer;
        b.offset              = 0;
        b.size                = VK_WHOLE_SIZE;

        VkDependencyInfo dep{VK_STRUCTURE_TYPE_DEPENDENCY_INFO};
        dep.bufferMemoryBarrierCount = 1;
        dep.pBufferMemoryBarriers    = &b;
        vkCmdPipelineBarrier2(cmd, &dep);
    }

} // vk
} // zzpp