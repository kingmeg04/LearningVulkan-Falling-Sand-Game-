#pragma once

#include "VkCommon.h"

namespace zzpp {
namespace vk {

    class Context;

    struct SamplerDesc {
        VkFilter mag = VK_FILTER_NEAREST, min = VK_FILTER_NEAREST;
        VkSamplerMipmapMode mipmap = VK_SAMPLER_MIPMAP_MODE_NEAREST;
        VkSamplerAddressMode address = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
        float maxAnisotropy = 0.0f;        // 0 = disabled
        float maxLod = 0.0f;
    };
    VkSampler createSampler(Context&, const SamplerDesc&);

} // vk
} // zzpp

