#include "Context.h"

#include <iostream>

#include <GLFW/glfw3.h>

#include "Device.h"

namespace zzpp {
namespace vk {

    namespace {
        const std::vector<const char*> kValidationLayers = {"VK_LAYER_KHRONOS_validation"};

        VKAPI_ATTR VkBool32 VKAPI_CALL debugCallback(
            VkDebugUtilsMessageSeverityFlagBitsEXT severity, VkDebugUtilsMessageTypeFlagsEXT,
            const VkDebugUtilsMessengerCallbackDataEXT* data, void*) {
            if (severity >= VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT)
                std::cerr << "[vk] " << data->pMessage << "\n";
            return VK_FALSE;
        }
    }

    Context::Context(const CtxConfig& cfg, GLFWwindow* window) : validation_(cfg.validation) {
        createInstance(cfg);
        if (validation_) createDebugMessenger();
        VK_CHECK(glfwCreateWindowSurface(instance_, window, nullptr, &surface_));

        DeviceCaps caps = pickPhysicalDevice(instance_, surface_);
        physical_    = caps.device;
        props_       = caps.properties;
        queueFamily_ = caps.queueFamily;

        createDevice(caps);
        createAllocator();
        createImmediateObjects();
    }

    void Context::createInstance(const CtxConfig& cfg) {
        VkApplicationInfo app{VK_STRUCTURE_TYPE_APPLICATION_INFO};
        app.pApplicationName = cfg.appName.c_str();
        app.pEngineName      = "ZZPP";
        app.apiVersion       = VK_API_VERSION_1_3;

        uint32_t n = 0;
        const char** glfwExt = glfwGetRequiredInstanceExtensions(&n);
        std::vector<const char*> extensions(glfwExt, glfwExt + n);
        if (validation_) extensions.push_back(VK_EXT_DEBUG_UTILS_EXTENSION_NAME);

        VkInstanceCreateInfo ci{VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO};
        ci.pApplicationInfo        = &app;
        ci.enabledExtensionCount   = static_cast<uint32_t>(extensions.size());
        ci.ppEnabledExtensionNames = extensions.data();
        if (validation_) {
            ci.enabledLayerCount   = static_cast<uint32_t>(kValidationLayers.size());
            ci.ppEnabledLayerNames = kValidationLayers.data();
        }
        VK_CHECK(vkCreateInstance(&ci, nullptr, &instance_));
    }

    void Context::createDebugMessenger() {
        VkDebugUtilsMessengerCreateInfoEXT ci{VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT};
        ci.messageSeverity = VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT |
                             VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT;
        ci.messageType     = VK_DEBUG_UTILS_MESSAGE_TYPE_GENERAL_BIT_EXT |
                             VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT |
                             VK_DEBUG_UTILS_MESSAGE_TYPE_PERFORMANCE_BIT_EXT;
        ci.pfnUserCallback = debugCallback;

        auto fn = reinterpret_cast<PFN_vkCreateDebugUtilsMessengerEXT>(
            vkGetInstanceProcAddr(instance_, "vkCreateDebugUtilsMessengerEXT"));
        if (fn) fn(instance_, &ci, nullptr, &messenger_);
    }

    void Context::createDevice(const DeviceCaps& caps) {
        // Extensions to enable: the required ones, plus any optional ones you add to `wanted`.
        // Only enabled if the GPU actually reports them.
        ExtMask wanted = requiredExtensions();
        // wanted[ExtMemoryBudget] = true;   // if enabled, also set VMA_ALLOCATOR_CREATE_EXT_MEMORY_BUDGET_BIT

        std::vector<const char*> deviceExtensions;
        for (std::size_t i = 0; i < ExtCount; ++i)
            if (wanted[i] && caps.extensions[i]) deviceExtensions.push_back(kExtNames[i]);

        float priority = 1.0f;
        VkDeviceQueueCreateInfo q{VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO};
        q.queueFamilyIndex = queueFamily_;
        q.queueCount       = 1;
        q.pQueuePriorities = &priority;

        VkPhysicalDeviceVulkan13Features f13{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES};
        f13.dynamicRendering = VK_TRUE;
        f13.synchronization2 = VK_TRUE;

        VkPhysicalDeviceVulkan12Features f12{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES};
        f12.descriptorIndexing                           = VK_TRUE;
        f12.runtimeDescriptorArray                       = VK_TRUE;
        f12.descriptorBindingPartiallyBound              = VK_TRUE;
        f12.descriptorBindingVariableDescriptorCount     = VK_TRUE;
        f12.shaderSampledImageArrayNonUniformIndexing    = VK_TRUE;
        f12.descriptorBindingSampledImageUpdateAfterBind = VK_TRUE;
        f12.pNext = &f13;

        VkPhysicalDeviceFeatures2 f2{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2};
        f2.features.samplerAnisotropy = VK_TRUE;
        f2.pNext = &f12;

        VkDeviceCreateInfo ci{VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO};
        ci.pNext                   = &f2;            // pEnabledFeatures must stay null
        ci.queueCreateInfoCount    = 1;
        ci.pQueueCreateInfos       = &q;
        ci.enabledExtensionCount   = static_cast<uint32_t>(deviceExtensions.size());
        ci.ppEnabledExtensionNames = deviceExtensions.data();
        VK_CHECK(vkCreateDevice(physical_, &ci, nullptr, &device_));

        vkGetDeviceQueue(device_, queueFamily_, 0, &queue_);
    }

    void Context::createAllocator() {
        VmaVulkanFunctions fns{};
        fns.vkGetInstanceProcAddr = vkGetInstanceProcAddr;
        fns.vkGetDeviceProcAddr   = vkGetDeviceProcAddr;

        VmaAllocatorCreateInfo ci{};
        ci.vulkanApiVersion = VK_API_VERSION_1_3;
        ci.instance         = instance_;
        ci.physicalDevice   = physical_;
        ci.device           = device_;
        ci.pVulkanFunctions = &fns;
        VK_CHECK(vmaCreateAllocator(&ci, &allocator_));
    }

    void Context::createImmediateObjects() {
        immediatePool_ = createCommandPool(VK_COMMAND_POOL_CREATE_TRANSIENT_BIT |
                                           VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT);
        VkFenceCreateInfo fi{VK_STRUCTURE_TYPE_FENCE_CREATE_INFO};
        VK_CHECK(vkCreateFence(device_, &fi, nullptr, &immediateFence_));
    }

    VkCommandPool Context::createCommandPool(VkCommandPoolCreateFlags flags) const {
        VkCommandPoolCreateInfo ci{VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO};
        ci.flags            = flags;
        ci.queueFamilyIndex = queueFamily_;
        VkCommandPool pool;
        VK_CHECK(vkCreateCommandPool(device_, &ci, nullptr, &pool));
        return pool;
    }

    void Context::immediateSubmit(const std::function<void(VkCommandBuffer)>& fn) {
        VkCommandBufferAllocateInfo ai{VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO};
        ai.commandPool        = immediatePool_;
        ai.level              = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
        ai.commandBufferCount = 1;
        VkCommandBuffer cmd;
        VK_CHECK(vkAllocateCommandBuffers(device_, &ai, &cmd));

        VkCommandBufferBeginInfo bi{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
        bi.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
        VK_CHECK(vkBeginCommandBuffer(cmd, &bi));
        fn(cmd);
        VK_CHECK(vkEndCommandBuffer(cmd));

        VkCommandBufferSubmitInfo cbi{VK_STRUCTURE_TYPE_COMMAND_BUFFER_SUBMIT_INFO};
        cbi.commandBuffer = cmd;
        VkSubmitInfo2 si{VK_STRUCTURE_TYPE_SUBMIT_INFO_2};
        si.commandBufferInfoCount = 1;
        si.pCommandBufferInfos    = &cbi;

        VK_CHECK(vkQueueSubmit2(queue_, 1, &si, immediateFence_));
        VK_CHECK(vkWaitForFences(device_, 1, &immediateFence_, VK_TRUE, UINT64_MAX));
        VK_CHECK(vkResetFences(device_, 1, &immediateFence_));
        vkFreeCommandBuffers(device_, immediatePool_, 1, &cmd);
    }

    Context::~Context() {
        vkDeviceWaitIdle(device_);
        vkDestroyFence(device_, immediateFence_, nullptr);
        vkDestroyCommandPool(device_, immediatePool_, nullptr);
        vmaDestroyAllocator(allocator_);          // after all buffers/images, before the device
        vkDestroyDevice(device_, nullptr);
        vkDestroySurfaceKHR(instance_, surface_, nullptr);
        if (messenger_) {
            auto fn = reinterpret_cast<PFN_vkDestroyDebugUtilsMessengerEXT>(
                vkGetInstanceProcAddr(instance_, "vkDestroyDebugUtilsMessengerEXT"));
            if (fn) fn(instance_, messenger_, nullptr);
        }
        vkDestroyInstance(instance_, nullptr);
    }

} // vk
} // zzpp