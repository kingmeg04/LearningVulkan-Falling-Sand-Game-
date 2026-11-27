#pragma once

#include <stdexcept>
#include <string>
#include <cstdint>

#include <vulkan/vulkan.h>
#include <vma/vk_mem_alloc.h>

#define VK_CHECK(x) do { VkResult _r = (x); if (_r != VK_SUCCESS) \
    throw std::runtime_error(std::string(#x) + " failed: " + std::to_string(_r)); } while (0)

namespace zzpp {
namespace vk {

    constexpr uint32_t FRAMES_IN_FLIGHT = 2;

}
}
