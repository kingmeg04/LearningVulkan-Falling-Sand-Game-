#include "Shader.h"

#include "Context.h" // ctx.allocator() | ctx.device()

namespace zzpp {
namespace vk {
    VkShaderModule createShaderModule(VkDevice d, const std::vector<char> &spirv) {
        if (spirv.empty() || spirv.size() % 4 != 0)
            throw std::runtime_error("invalid SPIR-V: size is not a non-zero multiple of 4 bytes");

        // Copy into a uint32_t buffer so the alignment is guaranteed
        std::vector<uint32_t> words(spirv.size() / 4);
        std::memcpy(words.data(), spirv.data(), spirv.size());

        VkShaderModuleCreateInfo ci{VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO};
        ci.codeSize = spirv.size();                // in bytes, not words
        ci.pCode    = words.data();

        VkShaderModule module = VK_NULL_HANDLE;
        VK_CHECK(vkCreateShaderModule(d, &ci, nullptr, &module));
        return module;
    }
    VkShaderModule loadShaderModule(Context& ctx, const std::filesystem::path& p) {
        std::vector<char> spirv = readFile(p);   // throws if the file is missing
        try {
            return createShaderModule(ctx.device(), spirv);
        } catch (const std::exception& e) {
            throw std::runtime_error(p.string() + ": " + e.what());   // name the file
        }
    }

    void destroyShaderModule(Context& ctx, VkShaderModule& module) {
        vkDestroyShaderModule(ctx.device(), module, nullptr);
        module = VK_NULL_HANDLE;
    }

} // vk
} // zzpp