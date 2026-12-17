#include "Sampler.h"

#include "Context.h" // ctx.allocator() | ctx.device()

namespace zzpp {
namespace vk {
    VkSampler createSampler(Context& ctx, const SamplerDesc& d) {
        VkSamplerCreateInfo ci{VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO};
        ci.magFilter    = d.mag;
        ci.minFilter    = d.min;
        ci.mipmapMode   = d.mipmap;
        ci.addressModeU = d.address;
        ci.addressModeV = d.address;
        ci.addressModeW = d.address;
        ci.mipLodBias   = 0.0f;
        ci.minLod       = 0.0f;
        ci.maxLod       = d.maxLod;
        ci.borderColor  = VK_BORDER_COLOR_INT_OPAQUE_BLACK;   // only used with CLAMP_TO_BORDER
        ci.unnormalizedCoordinates = VK_FALSE;
        ci.compareEnable           = VK_FALSE;
        ci.compareOp               = VK_COMPARE_OP_ALWAYS;

        // Anisotropy needs the device feature (enabled in createDevice) and is capped by a limit
        if (d.maxAnisotropy > 0.0f) {
            ci.anisotropyEnable = VK_TRUE;
            ci.maxAnisotropy    = std::min(d.maxAnisotropy, ctx.properties().limits.maxSamplerAnisotropy);
        }

        VkSampler s = VK_NULL_HANDLE;
        VK_CHECK(vkCreateSampler(ctx.device(), &ci, nullptr, &s));
        return s;
    }

    std::size_t SamplerCache::Hash::operator()(const SamplerDesc& d) const noexcept {
        // Starting value of the running hash (the FNV-1a offset basis; any fixed nonzero number works)
        std::size_t h = 1469598103934665603ull;
        // Folds one value into the running hash h (the Boost "hash_combine" pattern):
        //   0x9e3779b97f4a7c15   golden-ratio constant, spreads small inputs (enum values 0, 1, 2)
        //                        across all the bits so similar inputs don't hash similarly
        //   (h << 6) + (h >> 2)  mixes in the previous hash, so field order matters
        //                        and (a, b) hashes differently from (b, a)
        //   h ^= ...             writes the combined result back into h
        auto mix = [&h](std::size_t v) { h ^= v + 0x9e3779b97f4a7c15ull + (h << 6) + (h >> 2); };

        // Reads a float's raw 32 bits as an integer
        auto bits = [](float f) { uint32_t u; std::memcpy(&u, &f, sizeof u); return u; };

        mix(static_cast<std::size_t>(d.mag));       // magnification filter
        mix(static_cast<std::size_t>(d.min));       // minification filter
        mix(static_cast<std::size_t>(d.mipmap));    // mipmap mode
        mix(static_cast<std::size_t>(d.address));   // address mode (U, V and W share one value)
        mix(bits(d.maxAnisotropy));               // floats go in by bit pattern
        mix(bits(d.maxLod));
        return h;   // the bucket index is derived from this by the map
    }

    VkSampler SamplerCache::get(const SamplerDesc& d) {
        auto it = cache_.find(d);
        if (it != cache_.end()) return it->second;

        VkSampler s = createSampler(ctx_, d);
        cache_.emplace(d, s);
        return s;
    }

    SamplerCache::~SamplerCache() {
        for (auto& [desc, sampler] : cache_)
            vkDestroySampler(ctx_.device(), sampler, nullptr);
    }

} // vk
} // zzpp