#pragma once

#include <stdexcept>
#include <string>
#include <cstdint>

#include <vulkan/vulkan.h>
#include <vma/vk_mem_alloc.h>

#include "../core/Common.h"
#include "../core/Bitmask.h"
#include "../core/FileIO.h"

#define VK_CHECK(x) do { VkResult _r = (x); if (_r != VK_SUCCESS) \
    throw std::runtime_error(std::string(#x) + " failed: " + std::to_string(_r)); } while (0)

namespace zzpp {
namespace vk {

    const std::string COMPILER_OUT = (exeDir() / "../cmake-build-debug/").string();
    // TODO: change resource folder to use appData
    const std::string RESOURCES    = (exeDir() / "../resources/").string();

    // TODO: move to window properties in platform folder
    const uint32_t WIDTH = 800;
    const uint32_t HEIGHT = 600;

    constexpr uint32_t FRAMES_IN_FLIGHT = 2;

}
}
