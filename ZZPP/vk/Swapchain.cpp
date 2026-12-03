#include "Swapchain.h"

#include <algorithm> // for std::clamp

#include <GLFW/glfw3.h>

#include "Device.h"

namespace zzpp {
namespace vk {

    Swapchain::Swapchain(Context& ctx, GLFWwindow* window) : ctx_(ctx) {
        create(window, VK_NULL_HANDLE);
    }

    Swapchain::~Swapchain() {
        destroyPerImage();
        vkDestroySwapchainKHR(ctx_.device(), swapchain_, nullptr);
    }

    void Swapchain::create(GLFWwindow* window, VkSwapchainKHR oldSwapchain) {
        SwapchainSupport support = querySwapchainSupport(ctx_.physicalDevice(), ctx_.surface());

        VkSurfaceFormatKHR surfaceFormat = chooseFormat(support.formats);
        VkPresentModeKHR   presentMode   = chooseMode(support.modes);
        VkExtent2D         extent        = chooseExtent(support.caps, window);

        uint32_t imageCount = support.caps.minImageCount + 1;
        if (support.caps.maxImageCount > 0 && imageCount > support.caps.maxImageCount)
            imageCount = support.caps.maxImageCount;

        VkSwapchainCreateInfoKHR ci{VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR};
        ci.surface          = ctx_.surface();
        ci.minImageCount    = imageCount;
        ci.imageFormat      = surfaceFormat.format;
        ci.imageColorSpace  = surfaceFormat.colorSpace;
        ci.imageExtent      = extent;
        ci.imageArrayLayers = 1;
        ci.imageUsage       = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;   // add TRANSFER_DST_BIT if you blit into it
        ci.imageSharingMode = VK_SHARING_MODE_EXCLUSIVE;             // single queue family
        ci.preTransform     = support.caps.currentTransform;
        ci.compositeAlpha   = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR;
        ci.presentMode      = presentMode;
        ci.clipped          = VK_TRUE;
        ci.oldSwapchain     = oldSwapchain;

        VK_CHECK(vkCreateSwapchainKHR(ctx_.device(), &ci, nullptr, &swapchain_));

        format_ = surfaceFormat.format;
        extent_ = extent;

        // The driver may give more images than requested, so query the real count
        VK_CHECK(vkGetSwapchainImagesKHR(ctx_.device(), swapchain_, &imageCount, nullptr));
        images_.resize(imageCount);
        VK_CHECK(vkGetSwapchainImagesKHR(ctx_.device(), swapchain_, &imageCount, images_.data()));

        // One view and one render-finished semaphore per swapchain image
        views_.resize(imageCount);
        renderFinished_.resize(imageCount);
        for (uint32_t i = 0; i < imageCount; ++i) {
            VkImageViewCreateInfo vi{VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO};
            vi.image    = images_[i];
            vi.viewType = VK_IMAGE_VIEW_TYPE_2D;
            vi.format   = format_;
            vi.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1};
            VK_CHECK(vkCreateImageView(ctx_.device(), &vi, nullptr, &views_[i]));

            VkSemaphoreCreateInfo si{VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO};
            VK_CHECK(vkCreateSemaphore(ctx_.device(), &si, nullptr, &renderFinished_[i]));
        }
    }


    void Swapchain::recreate(GLFWwindow* window) {
        // Window minimized: framebuffer is 0x0, wait until it has a size again
        int w = 0, h = 0;
        glfwGetFramebufferSize(window, &w, &h);
        while (w == 0 || h == 0) {
            glfwWaitEvents();
            glfwGetFramebufferSize(window, &w, &h);
        }

        vkDeviceWaitIdle(ctx_.device());

        VkSwapchainKHR old = swapchain_;
        destroyPerImage();
        create(window, old);                               // reuses resources from `old`
        vkDestroySwapchainKHR(ctx_.device(), old, nullptr);
    }

    void Swapchain::destroyPerImage() {
        for (VkSemaphore s : renderFinished_) vkDestroySemaphore(ctx_.device(), s, nullptr);
        for (VkImageView v : views_)          vkDestroyImageView(ctx_.device(), v, nullptr);
        renderFinished_.clear();
        views_.clear();
        images_.clear();
    }

    bool Swapchain::acquire(VkSemaphore imageAvailable, uint32_t& imageIndex) {
        VkResult r = vkAcquireNextImageKHR(ctx_.device(), swapchain_, UINT64_MAX,
                                           imageAvailable, VK_NULL_HANDLE, &imageIndex);
        if (r == VK_ERROR_OUT_OF_DATE_KHR) return false;   // caller recreates and skips the frame
        if (r != VK_SUCCESS && r != VK_SUBOPTIMAL_KHR)
            throw std::runtime_error("failed to acquire swapchain image!");
        return true;                                       // SUBOPTIMAL is still usable this frame
    }
    bool Swapchain::present(uint32_t imageIndex, VkSemaphore waitSemaphore) {
        VkPresentInfoKHR pi{VK_STRUCTURE_TYPE_PRESENT_INFO_KHR};
        pi.waitSemaphoreCount = 1;
        pi.pWaitSemaphores    = &waitSemaphore;
        pi.swapchainCount     = 1;
        pi.pSwapchains        = &swapchain_;
        pi.pImageIndices      = &imageIndex;

        VkResult r = vkQueuePresentKHR(ctx_.queue(), &pi);
        if (r == VK_ERROR_OUT_OF_DATE_KHR || r == VK_SUBOPTIMAL_KHR) return false;   // recreate
        if (r != VK_SUCCESS) throw std::runtime_error("failed to present swapchain image!");
        return true;
    }

    VkFormat   Swapchain::format() const { return format_; }
    VkExtent2D Swapchain::extent() const { return extent_; }
    uint32_t   Swapchain::imageCount() const { return static_cast<uint32_t>(images_.size()); }
    VkImage Swapchain::image(uint32_t i) const {
        ZZPP_ASSERT(i < images_.size(), "Swapchain image index out of range");
        return images_[i];
    }
    VkImageView Swapchain::view(uint32_t i) const {
        ZZPP_ASSERT(i < views_.size(), "Swapchain view index out of range");
        return views_[i];
    }
    VkSemaphore Swapchain::renderFinished(uint32_t i) const {
        ZZPP_ASSERT(i < renderFinished_.size(), "Swapchain semaphore index out of range");
        return renderFinished_[i];
    }


    VkSurfaceFormatKHR Swapchain::chooseFormat(const std::vector<VkSurfaceFormatKHR>& formats) {
        for (const auto& f : formats)
            if (f.format == VK_FORMAT_B8G8R8A8_SRGB &&
                f.colorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR)
                return f;
        return formats[0];
    }

    VkPresentModeKHR Swapchain::chooseMode(const std::vector<VkPresentModeKHR>& modes) {
        for (auto m : modes)
            if (m == VK_PRESENT_MODE_MAILBOX_KHR) return m;
        return VK_PRESENT_MODE_FIFO_KHR;   // always available
    }


    VkExtent2D Swapchain::chooseExtent(const VkSurfaceCapabilitiesKHR& caps, GLFWwindow* window) {
        if (caps.currentExtent.width != std::numeric_limits<uint32_t>::max())
            return caps.currentExtent;

        int w, h;
        glfwGetFramebufferSize(window, &w, &h);
        return {
            std::clamp<uint32_t>(w, caps.minImageExtent.width,  caps.maxImageExtent.width),
            std::clamp<uint32_t>(h, caps.minImageExtent.height, caps.maxImageExtent.height)
        };
    }


} // vk
} // zzpp