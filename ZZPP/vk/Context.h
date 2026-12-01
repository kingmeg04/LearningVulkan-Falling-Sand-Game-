#pragma once

#include "VkCommon.h"

#include <functional>
#include <string>

struct GLFWwindow;


namespace zzpp {
namespace vk {

    struct DeviceCaps;

    struct CtxConfig {
        std::string appName = "ZZPP";
        bool validation = true;
    };

    class Context {
    public:

        Context(const CtxConfig&, GLFWwindow*);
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
        VkCommandPool createCommandPool(VkCommandPoolCreateFlags flags) const;

    private:
        void createInstance(const CtxConfig&);
        void createDebugMessenger();
        void createDevice(const DeviceCaps& caps);
        void createAllocator();
        void createImmediateObjects();

        #ifdef NDEBUG
                bool validation_ = false;
        #else
                bool validation_ = true;
        #endif

        VkInstance               instance_    = VK_NULL_HANDLE;
        VkDebugUtilsMessengerEXT messenger_   = VK_NULL_HANDLE;
        VkSurfaceKHR             surface_     = VK_NULL_HANDLE;

        VkPhysicalDevice         physical_    = VK_NULL_HANDLE;
        VkPhysicalDeviceProperties props_{};
        VkDevice                 device_      = VK_NULL_HANDLE;

        // TODO: (only if necessary) change queues to use several queue families to split different types of work
        // -> this means we'd need to make everything concurrent, which on small render scale increases overall cost
        VkQueue                  queue_       = VK_NULL_HANDLE;
        uint32_t                 queueFamily_ = ~0u;                // only using one queueFamily, as we render at smaller scale (PixelArt)

        VkCommandPool            immediatePool_  = VK_NULL_HANDLE;
        VkFence                  immediateFence_ = VK_NULL_HANDLE;

        VmaAllocator             allocator_   = nullptr;
    };

} // vk
} // zzpp