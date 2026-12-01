#include "Device.h"

#include "Context.h"

namespace zzpp {
namespace vk {
    SwapchainSupport querySwapchainSupport(VkPhysicalDevice device, VkSurfaceKHR surface) {
        SwapchainSupport s;
        VK_CHECK(vkGetPhysicalDeviceSurfaceCapabilitiesKHR(device, surface, &s.caps));

        uint32_t n = 0;
        VK_CHECK(vkGetPhysicalDeviceSurfaceFormatsKHR(device, surface, &n, nullptr));
        s.formats.resize(n);
        if (n) VK_CHECK(vkGetPhysicalDeviceSurfaceFormatsKHR(device, surface, &n, s.formats.data()));

        n = 0;
        VK_CHECK(vkGetPhysicalDeviceSurfacePresentModesKHR(device, surface, &n, nullptr));
        s.modes.resize(n);
        if (n) VK_CHECK(vkGetPhysicalDeviceSurfacePresentModesKHR(device, surface, &n, s.modes.data()));

        return s;
    }

    DeviceCaps checkDevice(VkPhysicalDevice device, VkSurfaceKHR surface) {
        DeviceCaps caps;
        caps.device = device;
        vkGetPhysicalDeviceProperties(device, &caps.properties);

        caps.features = queryFeatures(device);
        caps.extensions = queryExtensions(device);

        caps.queueFamily = findUniversalQueueFamily(device, surface);

        caps.score = rateDevice(device, surface);
        return caps;
    }

    uint32_t rateDevice(VkPhysicalDevice device, VkSurfaceKHR surface) {
        DeviceCaps caps = checkDevice(device, surface);
        SwapchainSupport sc = querySwapchainSupport(device, surface);

        bool valid =
            caps.properties.apiVersion >= VK_API_VERSION_1_3    &&
            caps.features.containsAll(requiredFeatures())       &&
            caps.extensions.containsAll(requiredExtensions())   &&
            !sc.formats.empty() && !sc.modes.empty()            &&
            caps.queueFamily != ~0u;

        return valid ?
            // TODO: scoring
            1 + 4*caps.properties.deviceType == VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU
            : // >0 score if valid candidate
            0;
    }

    bool hasRequiredFeatures(const FeatureMask& features) {
        return features.containsAll(requiredFeatures());
    }
    bool hasRequiredExtensions(const ExtMask& extensions) {
        return extensions.containsAll(requiredExtensions());
    }

    FeatureMask requiredFeatures() {
        FeatureMask m;
        m[FeatDynamicRendering]   = true;
        m[FeatSynchronization2]   = true;
        m[FeatDescriptorIndexing] = true;
        m[FeatSamplerAnisotropy]  = true;
        return m;
    }
    ExtMask requiredExtensions() {
        ExtMask m;
        m[KhrSwapchain] = true;     // MemoryBudget is optional, so not set
        return m;
    }

    // DeviceSelection.cpp
    FeatureMask queryFeatures(VkPhysicalDevice device) {
        VkPhysicalDeviceVulkan13Features f13{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES};
        VkPhysicalDeviceVulkan12Features f12{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES};
        VkPhysicalDeviceVulkan11Features f11{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_1_FEATURES};
        f11.pNext = &f12;
        f12.pNext = &f13;

        VkPhysicalDeviceFeatures2 f2{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2};
        f2.pNext = &f11;
        vkGetPhysicalDeviceFeatures2(device, &f2);   // driver fills every struct in the chain

        FeatureMask m;
        auto set = [&](Feature f, VkBool32 supported) { if (supported) m[f] = true; };

        set(FeatDynamicRendering,     f13.dynamicRendering);
        set(FeatSynchronization2,     f13.synchronization2);

        set(FeatDescriptorIndexing,
            f12.descriptorIndexing &&
            f12.runtimeDescriptorArray &&
            f12.descriptorBindingPartiallyBound &&
            f12.descriptorBindingVariableDescriptorCount &&
            f12.shaderSampledImageArrayNonUniformIndexing &&
            f12.descriptorBindingSampledImageUpdateAfterBind);

        set(FeatBufferDeviceAddress,  f12.bufferDeviceAddress);
        set(FeatDrawIndirectCount,    f12.drawIndirectCount);
        set(FeatTimelineSemaphore,    f12.timelineSemaphore);

        set(FeatShaderDrawParameters, f11.shaderDrawParameters);

        set(FeatSamplerAnisotropy,    f2.features.samplerAnisotropy);
        set(FeatMultiDrawIndirect,    f2.features.multiDrawIndirect);

        return m;
    }
    ExtMask queryExtensions(VkPhysicalDevice device) {
        uint32_t n = 0;
        vkEnumerateDeviceExtensionProperties(device, nullptr, &n, nullptr);
        std::vector<VkExtensionProperties> props(n);
        vkEnumerateDeviceExtensionProperties(device, nullptr, &n, props.data());

        ExtMask m;
        for (std::size_t i = 0; i < ExtCount; ++i)
            for (const auto& p : props)
                if (std::strcmp(p.extensionName, kExtNames[i]) == 0) { m[i] = true; break; }

        // Dependencies: only report a bit if what it needs is present too
        if (m[KhrPresentWait] && !m[KhrPresentId])                   m[KhrPresentWait] = false;
        if (m[ExtGraphicsPipelineLibrary] && !m[KhrPipelineLibrary]) m[ExtGraphicsPipelineLibrary] = false;

        return m;
    }



    DeviceCaps pickPhysicalDevice(VkInstance instance, VkSurfaceKHR surface) {
        // throw an error along the lines of no suitable GPU found if forall devices : rateDevice(device) <= 0

        uint32_t n = 0;
        VK_CHECK(vkEnumeratePhysicalDevices(instance, &n, nullptr));
        std::vector<VkPhysicalDevice> devices(n);
        VK_CHECK(vkEnumeratePhysicalDevices(instance, &n, devices.data()));

        DeviceCaps bestCaps;
        bestCaps.score = 0;
        DeviceCaps caps;
        for (VkPhysicalDevice device : devices) {
            caps = checkDevice(device, surface);
            if (caps.score > bestCaps.score) bestCaps = caps;
            #ifndef NDEBUG
                std::cout << std::endl << "Device: " << caps.properties.deviceName << " | Score: " << caps.score << std::endl;
                std::cout << "Best Device: " << bestCaps.properties.deviceName << " | Score: " << bestCaps.score << std::endl;
            #endif
        }

        if (bestCaps.score == 0) throw std::runtime_error("No suitable GPU device found fulfilling the necessary requirements.");

        #ifndef NDEBUG
        if (bestCaps.score > 0) std::cout << "Chosen Device: " << bestCaps.properties.deviceName << " | Score: " << bestCaps.score << std::endl;
        #endif

        return bestCaps;
    }

    uint32_t findUniversalQueueFamily(VkPhysicalDevice device, VkSurfaceKHR surface) {
        uint32_t n = 0;
        vkGetPhysicalDeviceQueueFamilyProperties(device, &n, nullptr);
        std::vector<VkQueueFamilyProperties> families(n);
        vkGetPhysicalDeviceQueueFamilyProperties(device, &n, families.data());

        constexpr VkQueueFlags required = VK_QUEUE_GRAPHICS_BIT | VK_QUEUE_COMPUTE_BIT;

        for (uint32_t i = 0; i < n; ++i) {
            if ((families[i].queueFlags & required) != required) continue;

            VkBool32 present = VK_FALSE;
            VK_CHECK(vkGetPhysicalDeviceSurfaceSupportKHR(device, i, surface, &present));
            if (present) return i;
        }
        return ~0u;   // none found
    }

} // vk
} // zzpp