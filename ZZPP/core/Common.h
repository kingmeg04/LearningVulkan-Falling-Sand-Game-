#pragma once

#include <cstdint>
#include <stdexcept>

#ifndef NDEBUG
#define ZZPP_ASSERT(cond, msg) \
    do { if (!(cond)) throw std::logic_error(msg); } while (0)
#else
    #define ZZPP_ASSERT(cond, msg) ((void)0) // remove check
#endif