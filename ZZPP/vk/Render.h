#pragma once

#include <vector>

#include "Image.h"

namespace zzpp {
namespace vk {

    class Context;

    struct RenderTarget {
        std::vector<Image> colors;     // 1 for most passes, 2-3 for the G-buffer
        Image depth;                   // view == VK_NULL_HANDLE if no depth
        VkExtent2D extent{};
    };

    struct RenderTargetDesc {
        VkExtent2D extent;
        std::vector<VkFormat> colorFormats;
        VkFormat depthFormat = VK_FORMAT_UNDEFINED;
        VkImageUsageFlags extraColorUsage = VK_IMAGE_USAGE_SAMPLED_BIT;   // so later passes can read it
    };

    RenderTarget createRenderTarget(Context&, const RenderTargetDesc&);
    void destroyRenderTarget(Context&, RenderTarget&);

    struct PassClear { std::vector<VkClearValue> colors; VkClearDepthStencilValue depth{1.0f, 0}; };

    // Transitions attachments to ATTACHMENT layouts, then vkCmdBeginRendering
    void beginPass(VkCommandBuffer, RenderTarget&, const PassClear&, bool clear = true);
    void endPass(VkCommandBuffer);   // vkCmdEndRendering

    // Variant for rendering straight into a swapchain image view (upscale/UI pass)
    void beginPassToView(VkCommandBuffer, VkImageView, VkExtent2D, const VkClearValue*);

} // vk
} // zzpp


