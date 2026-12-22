#pragma once
#include <cstdint>

struct Decoded {
    uint32_t opcode, rd, rs1, rs2, funct3, funct7;
    int32_t immediate;
};

Decoded decode(uint32_t inst);
