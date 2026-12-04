#include "Render.h"

#include "Context.h"
#include "Barrier.h"

namespace zzpp {
namespace vk {
    namespace {

        void setViewportAndScissor(VkCommandBuffer cmd, VkExtent2D extent) {
            VkViewport vp{0.0f, 0.0f, float(extent.width), float(extent.height), 0.0f, 1.0f};
            VkRect2D   sc{{0, 0}, extent};
            vkCmdSetViewport(cmd, 0, 1, &vp);
            vkCmdSetScissor(cmd, 0, 1, &sc);
        }

    }

    std::vector<VkFormat> RenderTarget::colorFormats() const {
        std::vector<VkFormat> f;
        for (const Image& c : colors) f.push_back(c.format);
        return f;
    }

    RenderTarget createRenderTarget(Context& ctx, const RenderTargetDesc& d) {
        RenderTarget rt;
        rt.extent = d.extent;

        for (VkFormat fmt : d.colorFormats) {
            ImageDesc id;
            id.extent = d.extent;
            id.format = fmt;
            id.usage  = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | d.extraColorUsage;
            rt.colors.push_back(createImage(ctx, id));
        }

        if (d.depthFormat != VK_FORMAT_UNDEFINED) {
            ImageDesc id;
            id.extent = d.extent;
            id.format = d.depthFormat;
            id.usage  = VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT;
            id.aspect = VK_IMAGE_ASPECT_DEPTH_BIT;
            rt.depth  = createImage(ctx, id);
        }
        return rt;
    }

    void destroyRenderTarget(Context& ctx, RenderTarget& rt) {
        for (Image& c : rt.colors) destroyImage(ctx, c);
        rt.colors.clear();
        if (rt.depth.view != VK_NULL_HANDLE) destroyImage(ctx, rt.depth);
        rt = {};
    }

    void beginPass(VkCommandBuffer cmd, RenderTarget& rt, const PassClear& clear, bool doClear) {
        // Transition first, so a pass cannot forget it
        for (Image& c : rt.colors) toColorAttachment(cmd, c);
        const bool hasDepth = rt.depth.view != VK_NULL_HANDLE;
        if (hasDepth) toDepthAttachment(cmd, rt.depth);

        std::vector<VkRenderingAttachmentInfo> colorInfos(rt.colors.size());
        for (size_t i = 0; i < rt.colors.size(); ++i) {
            VkRenderingAttachmentInfo& a = colorInfos[i];
            a.sType       = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO;
            a.imageView   = rt.colors[i].view;
            a.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
            a.loadOp      = doClear ? VK_ATTACHMENT_LOAD_OP_CLEAR : VK_ATTACHMENT_LOAD_OP_LOAD;
            a.storeOp     = VK_ATTACHMENT_STORE_OP_STORE;
            if (i < clear.colors.size()) a.clearValue = clear.colors[i];
        }

        VkRenderingAttachmentInfo depthInfo{VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO};
        if (hasDepth) {
            depthInfo.imageView   = rt.depth.view;
            depthInfo.imageLayout = VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL;
            depthInfo.loadOp      = doClear ? VK_ATTACHMENT_LOAD_OP_CLEAR : VK_ATTACHMENT_LOAD_OP_LOAD;
            depthInfo.storeOp     = VK_ATTACHMENT_STORE_OP_DONT_CARE;   // not sampled later
            depthInfo.clearValue.depthStencil = clear.depth;
        }

        VkRenderingInfo ri{VK_STRUCTURE_TYPE_RENDERING_INFO};
        ri.renderArea           = {{0, 0}, rt.extent};
        ri.layerCount           = 1;
        ri.colorAttachmentCount = static_cast<uint32_t>(colorInfos.size());
        ri.pColorAttachments    = colorInfos.data();
        ri.pDepthAttachment     = hasDepth ? &depthInfo : nullptr;

        vkCmdBeginRendering(cmd, &ri);
        setViewportAndScissor(cmd, rt.extent);
    }

    void beginPassToView(VkCommandBuffer cmd, VkImageView view, VkExtent2D extent, const VkClearValue* clear) {
        // Caller has already transitioned the swapchain image to COLOR_ATTACHMENT_OPTIMAL
        VkRenderingAttachmentInfo a{VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO};
        a.imageView   = view;
        a.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
        a.loadOp      = clear ? VK_ATTACHMENT_LOAD_OP_CLEAR : VK_ATTACHMENT_LOAD_OP_LOAD;
        a.storeOp     = VK_ATTACHMENT_STORE_OP_STORE;
        if (clear) a.clearValue = *clear;

        VkRenderingInfo ri{VK_STRUCTURE_TYPE_RENDERING_INFO};
        ri.renderArea           = {{0, 0}, extent};
        ri.layerCount           = 1;
        ri.colorAttachmentCount = 1;
        ri.pColorAttachments    = &a;

        vkCmdBeginRendering(cmd, &ri);
        setViewportAndScissor(cmd, extent);
    }

    void endPass(VkCommandBuffer cmd) {
        vkCmdEndRendering(cmd);
    }

} // vk
} // zzpp