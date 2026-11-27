#include "FileIO.h"

namespace zzpp {
    static std::filesystem::path exeDir() {
    #ifdef _WIN32
        char buf[APP_MAX_PATH];
        GetModuleFileNameA(nullptr, buf, APP_MAX_PATH);
        return std::filesystem::path(buf).parent_path();
    #else
        return std::filesystem::canonical("/proc/self/exe").parent_path();
    #endif
    }
} // zzpp