#pragma once

#include <vector>

#include "Context.h"

namespace zzpp {
namespace vk {

    class Context;
    struct GLFWwindow;

    class Swapchain {
    public:
        Swapchain(Context&, GLFWwindow*);
        ~Swapchain();

        void recreate(GLFWwindow*);               // minimize wait loop lives in Window/Application; this just rebuilds

        // Returns false if out of date (caller should recreate and skip the frame)
        bool acquire(VkSemaphore imageAvailable, uint32_t& imageIndex);
        bool present(uint32_t imageIndex, VkSemaphore waitSemaphore);

        VkFormat    format()  const;
        VkExtent2D  extent()  const;
        uint32_t    imageCount() const;
        VkImage     image(uint32_t i) const;
        VkImageView view(uint32_t i)  const;
        VkSemaphore renderFinished(uint32_t imageIndex) const;   // per-image

    private:
        struct Support { VkSurfaceCapabilitiesKHR caps; std::vector<VkSurfaceFormatKHR> formats;
            std::vector<VkPresentModeKHR> modes; };
        static Support query(VkPhysicalDevice, VkSurfaceKHR);
        VkSurfaceFormatKHR chooseFormat(...);   VkPresentModeKHR chooseMode(...);
        VkExtent2D chooseExtent(const VkSurfaceCapabilitiesKHR&, GLFWwindow*);

        Context& ctx_;
        VkSwapchainKHR swapchain_;
        VkFormat format_; VkExtent2D extent_;
        std::vector<VkImage> images_;
        std::vector<VkImageView> views_;
        std::vector<VkSemaphore> renderFinished_;
    };

} // vk
} // zzpp

