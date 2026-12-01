#pragma once

#include <optional>
#include <vector>

#include "VkCommon.h"

namespace zzpp {
namespace vk {

    enum Feature : std::size_t {
        FeatDynamicRendering,           // Vulkan13Features::dynamicRendering
        FeatSynchronization2,           // Vulkan13Features::synchronization2
        FeatDescriptorIndexing,         // Vulkan12Features: 6 grouped bits (see queryFeatures)
        FeatSamplerAnisotropy,          // VkPhysicalDeviceFeatures::samplerAnisotropy
        FeatBufferDeviceAddress,        // Vulkan12Features::bufferDeviceAddress (+ VMA_ALLOCATOR_CREATE_BUFFER_DEVICE_ADDRESS_BIT)
        FeatShaderDrawParameters,       // Vulkan11Features::shaderDrawParameters
        FeatDrawIndirectCount,          // Vulkan12Features::drawIndirectCount
        FeatMultiDrawIndirect,          // VkPhysicalDeviceFeatures::multiDrawIndirect
        FeatTimelineSemaphore,          // Vulkan12Features::timelineSemaphore

        FeatCount
    };

    enum Ext : std::size_t {
        KhrSwapchain,                   // required; no feature struct
        ExtMemoryBudget,                // no feature struct (+ VMA_ALLOCATOR_CREATE_EXT_MEMORY_BUDGET_BIT)
        ExtMemoryPriority,              // VkPhysicalDeviceMemoryPriorityFeaturesEXT
        ExtShaderObject,                // VkPhysicalDeviceShaderObjectFeaturesEXT
        KhrPipelineLibrary,             // required by ExtGraphicsPipelineLibrary
        ExtGraphicsPipelineLibrary,     // VkPhysicalDeviceGraphicsPipelineLibraryFeaturesEXT (needs KhrPipelineLibrary)
        ExtSwapchainMaintenance1,       // VkPhysicalDeviceSwapchainMaintenance1FeaturesEXT (also needs instance ext VK_KHR_surface_maintenance1)
        KhrDynamicRenderingLocalRead,   // VkPhysicalDeviceDynamicRenderingLocalReadFeaturesKHR (core in 1.4)
        KhrPresentId,                   // VkPhysicalDevicePresentIdFeaturesKHR
        KhrPresentWait,                 // VkPhysicalDevicePresentWaitFeaturesKHR (needs KhrPresentId)

        ExtCount
    };

    inline constexpr const char* kExtNames[] = {
        VK_KHR_SWAPCHAIN_EXTENSION_NAME,                        // KhrSwapchain
        VK_EXT_MEMORY_BUDGET_EXTENSION_NAME,                    // ExtMemoryBudget
        VK_EXT_MEMORY_PRIORITY_EXTENSION_NAME,                  // ExtMemoryPriority
        VK_EXT_SHADER_OBJECT_EXTENSION_NAME,                    // ExtShaderObject
        VK_KHR_PIPELINE_LIBRARY_EXTENSION_NAME,                 // KhrPipelineLibrary
        VK_EXT_GRAPHICS_PIPELINE_LIBRARY_EXTENSION_NAME,        // ExtGraphicsPipelineLibrary
        VK_EXT_SWAPCHAIN_MAINTENANCE_1_EXTENSION_NAME,          // ExtSwapchainMaintenance1
        VK_KHR_DYNAMIC_RENDERING_LOCAL_READ_EXTENSION_NAME,     // KhrDynamicRenderingLocalRead
        VK_KHR_PRESENT_ID_EXTENSION_NAME,                       // KhrPresentId
        VK_KHR_PRESENT_WAIT_EXTENSION_NAME,                     // KhrPresentWait
    };

    using FeatureMask = StaticBitmask<(FeatCount + 7) / 8>;
    using ExtMask     = StaticBitmask<(ExtCount + 7) / 8>;

    struct DeviceCaps {
        VkPhysicalDevice device = VK_NULL_HANDLE;
        VkPhysicalDeviceProperties properties{};
        FeatureMask features{};
        ExtMask extensions{};
        uint32_t queueFamily = ~0u;      // universal graphics+compute+transfer+present family
        uint32_t score = 0;              // from rateDevice, kept for logging or tie-breaks
    };

    struct SwapchainSupport {
        VkSurfaceCapabilitiesKHR caps;
        std::vector<VkSurfaceFormatKHR> formats;
        std::vector<VkPresentModeKHR> modes;
    };
    SwapchainSupport querySwapchainSupport(VkPhysicalDevice, VkSurfaceKHR);

    DeviceCaps checkDevice(VkPhysicalDevice, VkSurfaceKHR);
    uint32_t rateDevice(VkPhysicalDevice, VkSurfaceKHR);   // 0 = unsuitable
    bool hasRequiredFeatures(const FeatureMask&);   // vkGetPhysicalDeviceFeatures2: dynamicRendering,
    // synchronization2, descriptorIndexing bits, samplerAnisotropy
    bool hasRequiredExtensions(const ExtMask&);

    FeatureMask requiredFeatures();
    ExtMask     requiredExtensions();

    FeatureMask queryFeatures(VkPhysicalDevice);
    ExtMask     queryExtensions(VkPhysicalDevice);

    DeviceCaps pickPhysicalDevice(VkInstance, VkSurfaceKHR); // Throws if none are suitable
    uint32_t findUniversalQueueFamily(VkPhysicalDevice, VkSurfaceKHR);  // GRAPHICS|COMPUTE|TRANSFER + present

} // vk
} // zzpp

