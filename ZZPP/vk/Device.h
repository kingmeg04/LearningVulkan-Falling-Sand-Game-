#pragma once

#include <optional>
#include <vector>

#include "VkCommon.h"

namespace zzpp {
namespace vk {

    struct DeviceCaps {
        VkPhysicalDevice device = VK_NULL_HANDLE;
        VkPhysicalDeviceProperties properties{};
        uint32_t queueFamily = ~0u;      // universal graphics+compute+transfer+present family
        uint32_t score = 0;              // from rateDevice, kept for logging or tie-breaks
    };

    struct SwapchainSupport {
        VkSurfaceCapabilitiesKHR caps;
        std::vector<VkSurfaceFormatKHR> formats;
        std::vector<VkPresentModeKHR> modes;
    };
    SwapchainSupport querySwapchainSupport(VkPhysicalDevice, VkSurfaceKHR);

    std::optional<DeviceCaps> checkDevice(VkPhysicalDevice, VkSurfaceKHR, const std::vector<const char*>& requiredExtensions);
    uint32_t rateDevice(VkPhysicalDevice, VkSurfaceKHR, const std::vector<const char*>& requiredExtensions);   // 0 = unsuitable
    DeviceCaps pickPhysicalDevice(VkInstance, VkSurfaceKHR, const std::vector<const char*>& requiredExtensions); // Throws if none are suitable

    bool hasRequiredFeatures(VkPhysicalDevice);   // vkGetPhysicalDeviceFeatures2: dynamicRendering,
    // synchronization2, descriptorIndexing bits, samplerAnisotropy
    bool hasRequiredExtensions(VkPhysicalDevice, const std::vector<const char*>&);
    uint32_t findUniversalQueueFamily(VkPhysicalDevice, VkSurfaceKHR);  // GRAPHICS|COMPUTE|TRANSFER + present

} // vk
} // zzpp

