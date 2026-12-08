#pragma once

#include <vector>
#include <filesystem>

#include "VkCommon.h"

namespace zzpp {
namespace vk {

    class Context;

    VkShaderModule createShaderModule(VkDevice, const std::vector<char>& spirv);
    VkShaderModule loadShaderModule(Context&, const std::filesystem::path&);   // readFile + create

    void destroyShaderModule(Context& ctx, VkShaderModule& module);
} // vk
} // zzpp

