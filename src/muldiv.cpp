#include "muldiv.h"

#include <cstdint>

uint32_t muldiv(uint32_t funct3, uint32_t a, uint32_t b) {
    switch (funct3) {
        case 0x0: return static_cast<int32_t>(a * b);
        case 0x1:
            return static_cast<int32_t>(
                static_cast<int64_t>((static_cast<int64_t>(static_cast<int32_t>(a))) *
                    (static_cast<int64_t>(static_cast<int32_t>(b)))) >>
                32);
        case 0x2:
            return static_cast<int32_t>(
                (static_cast<int64_t>(static_cast<int32_t>(a)) * static_cast<uint64_t>(b)) >> 32);
        case 0x3: return static_cast<uint64_t>(a) * static_cast<uint64_t>(b) >> 32;
        case 0x4: {
            int32_t x = static_cast<int32_t>(a);
            int32_t y = static_cast<int32_t>(b);
            if (y == 0) return -1;
            if (x == INT32_MIN && y == -1) return x;
            return x / y;
        }
        case 0x5: {
            if (b == 0) return UINT32_MAX;
            return a / b;
        }
        case 0x6: {
            int32_t x = a;
            int32_t y = b;
            if (y == 0) return x;
            if (x == INT32_MIN && y == -1) return 0;
            return x % y;
        }
        case 0x7: {
            if (b == 0) return a;
            return a % b;
        }
    }
    return 0;
}
