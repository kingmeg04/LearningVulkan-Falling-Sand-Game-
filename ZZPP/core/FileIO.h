#pragma once

#include <filesystem>
/*
#include <iostream>
#include <stdexcept>
#include <cstdlib>
#include <cstdint>
#include <fstream>
#include <cstring>
*/

#if defined(_WIN32)
    #include <windows.h>
    // Use 32,767 if supporting long paths, or MAX_PATH (260) for legacy
    #define APP_MAX_PATH 260
#elif defined(__APPLE__)
    #include <sys/syslimits.h>
    #define APP_MAX_PATH PATH_MAX
#elif defined(__linux__) || defined(__unix__)
    #include <limits.h>
    #define APP_MAX_PATH PATH_MAX
#else
    #define APP_MAX_PATH 4096
#endif


namespace zzpp {

    std::filesystem::path exeDir();
    std::vector<char> readFile(const std::filesystem::path& filepath);
} // zzpp
