#pragma once

#include "VkCommon.h"
#include "Image.h"

#include <vector>

namespace zzpp {
namespace vk {

    class Context;

    struct RenderTarget {
        std::vector<Image> colors;     // 1 for most passes, 2-3 for the G-buffer
        Image depth;                   // view == VK_NULL_HANDLE if there is no depth
        VkExtent2D extent{};

        std::vector<VkFormat> colorFormats() const;   // pipeline builder needs these
    };

    struct RenderTargetDesc {
        VkExtent2D extent{};
        std::vector<VkFormat> colorFormats;
        VkFormat depthFormat = VK_FORMAT_UNDEFINED;
        VkImageUsageFlags extraColorUsage = VK_IMAGE_USAGE_SAMPLED_BIT;   // so later passes can read it
    };

    struct PassClear {
        std::vector<VkClearValue> colors;
        VkClearDepthStencilValue  depth{1.0f, 0};
    };

    RenderTarget createRenderTarget(Context&, const RenderTargetDesc&);
    void destroyRenderTarget(Context&, RenderTarget&);

    void beginPass(VkCommandBuffer, RenderTarget&, const PassClear&, bool clear = true);
    void beginPassToView(VkCommandBuffer, VkImageView, VkExtent2D, const VkClearValue* clear);   // swapchain
    void endPass(VkCommandBuffer);

} // vk
} // zzpp