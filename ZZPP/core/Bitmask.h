#pragma once

#include <cstdint>

#include "Common.h"

namespace zzpp {

    template <std::size_t NumBytes>
    struct StaticBitmask {
        uint8_t data[NumBytes]{};

        struct BitProxy {
            uint8_t& byte;
            uint8_t  mask;

            BitProxy& operator=(bool value) noexcept {
                if (value) byte |= mask;
                else       byte &= static_cast<uint8_t>(~mask);
                return *this;
            }
            operator bool() const noexcept { return (byte & mask) != 0; }
        };

        BitProxy operator[](std::size_t i) {
            ZZPP_ASSERT(i < bit_size(), "Index is larger than bitmask");
            return BitProxy{data[i >> 3], static_cast<uint8_t>(1u << (i & 7))};
        }
        bool operator[](std::size_t i) const {
            ZZPP_ASSERT(i < bit_size(), "Index is larger than bitmask");
            return (data[i >> 3] >> (i & 7)) & 1u;
        }

        StaticBitmask operator&(const StaticBitmask& o) const noexcept {
            StaticBitmask r;
            for (std::size_t i = 0; i < NumBytes; ++i)
                r.data[i] = static_cast<uint8_t>(data[i] & o.data[i]);
            return r;
        }
        StaticBitmask operator|(const StaticBitmask& o) const noexcept {
            StaticBitmask r;
            for (std::size_t i = 0; i < NumBytes; ++i)
                r.data[i] = static_cast<uint8_t>(data[i] | o.data[i]);
            return r;
        }
        bool operator==(const StaticBitmask& o) const noexcept {
            return std::memcmp(data, o.data, NumBytes) == 0;   // <cstring>
        }

        bool containsAll(const StaticBitmask& required) const noexcept {
            for (std::size_t i = 0; i < NumBytes; ++i)
                if ((data[i] & required.data[i]) != required.data[i]) return false;
            return true;
        }
        StaticBitmask missing(const StaticBitmask& req) const noexcept {
            StaticBitmask r;
            for (std::size_t i = 0; i < NumBytes; ++i)
                r.data[i] = static_cast<uint8_t>(req.data[i] & ~data[i]);
            return r;
        }

        static constexpr std::size_t bit_size()  noexcept { return NumBytes * 8; }
        static constexpr std::size_t byte_size() noexcept { return NumBytes; }
    };

}