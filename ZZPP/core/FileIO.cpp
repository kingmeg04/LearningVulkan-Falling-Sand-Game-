#include "FileIO.h"

namespace zzpp {
    std::filesystem::path exeDir() {
    #ifdef _WIN32
        char buf[APP_MAX_PATH];
        GetModuleFileNameA(nullptr, buf, APP_MAX_PATH);
        return std::filesystem::path(buf).parent_path();
    #else
        return std::filesystem::canonical("/proc/self/exe").parent_path();
    #endif
    }

    std::vector<char> readFile(const std::filesystem::path& filepath) {
        std::ifstream file(filepath, std::ios::ate | std::ios::binary);

        if (!file.is_open()) {
            throw std::runtime_error("failed to open " + filepath.string() + "!");
        }

        const std::streampos pos = file.tellg();
        if (pos < 0) {
            throw std::runtime_error("failed to determine size of " + filepath.string() + "!");
        }

        const auto fileSize = static_cast<size_t>(pos);
        std::vector<char> buffer(fileSize);

        file.seekg(0);
        if (!file.read(buffer.data(), static_cast<std::streamsize>(fileSize))) {
            throw std::runtime_error("failed to read " + filepath.string() + "!");
        }

        return buffer;
    }
} // zzpp