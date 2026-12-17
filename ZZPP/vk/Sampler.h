#pragma once

#include "VkCommon.h"

namespace zzpp {
namespace vk {

    class Context;

    struct SamplerDesc {
        VkFilter            mag           = VK_FILTER_NEAREST;
        VkFilter            min           = VK_FILTER_NEAREST;
        VkSamplerMipmapMode mipmap        = VK_SAMPLER_MIPMAP_MODE_NEAREST;
        VkSamplerAddressMode address      = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
        float               maxAnisotropy = 0.0f;   // 0 = disabled
        float               maxLod        = 0.0f;   // 0 = base level only; VK_LOD_CLAMP_NONE for full chain

        bool operator==(const SamplerDesc&) const = default;   // C++20
    };

    VkSampler createSampler(Context&, const SamplerDesc&);

    // Hands out one sampler per distinct description; owns and destroys them.
    class SamplerCache {
    public:
        explicit SamplerCache(Context& ctx) : ctx_(ctx) {}
        ~SamplerCache();
        SamplerCache(const SamplerCache&)            = delete;
        SamplerCache& operator=(const SamplerCache&) = delete;

        VkSampler get(const SamplerDesc&);

    private:
        struct Hash { std::size_t operator()(const SamplerDesc&) const noexcept; };

        Context& ctx_;
        std::unordered_map<SamplerDesc, VkSampler, Hash> cache_;
    };

} // vk
} // zzpp

