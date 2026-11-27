#pragma once

#include "VkCommon.h"

#include <functional>
#include <string>

struct GLFWwindow;

namespace zzpp {
namespace vk {

    class Context {
    public:
        struct Config {
            std::string appName = "ZZPP";
            bool validation = true;
        };

        Context(const Config&, GLFWwindow*);
        ~Context();
        Context(const Context&) = delete;
        Context& operator=(const Context&) = delete;

        VkInstance       instance()       const { return instance_; }
        VkPhysicalDevice physicalDevice() const { return physical_; }
        VkDevice         device()         const { return device_; }
        VkQueue          queue()          const { return queue_; }
        uint32_t         queueFamily()    const { return queueFamily_; }
        VkSurfaceKHR     surface()        const { return surface_; }
        VmaAllocator     allocator()      const { return allocator_; }
        const VkPhysicalDeviceProperties& properties() const { return props_; }

        void immediateSubmit(const std::function<void(VkCommandBuffer)>& fn);
        VkCommandPool createCommandPool(VkCommandPoolCreateFlags flags);

    private:
        VkInstance               instance_    = VK_NULL_HANDLE;
        VkDebugUtilsMessengerEXT messenger_   = VK_NULL_HANDLE;
        VkSurfaceKHR             surface_     = VK_NULL_HANDLE;

        VkPhysicalDevice         physical_    = VK_NULL_HANDLE;
        VkPhysicalDeviceProperties props_{};
        VkDevice                 device_      = VK_NULL_HANDLE;

        VkQueue                  queue_       = VK_NULL_HANDLE;
        uint32_t                 queueFamily_ = ~0u;

        VkCommandPool            immediatePool_  = VK_NULL_HANDLE;
        VkFence                  immediateFence_ = VK_NULL_HANDLE;

        VmaAllocator             allocator_   = nullptr;
    };

} // vk
} // zzpp