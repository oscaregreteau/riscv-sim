#include <array>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <vector>

struct Decoded {
    uint32_t opcode, rd, rs1, rs2, funct3, funct7;
    int32_t immediate;
};

int32_t immI(uint32_t inst) { return static_cast<int32_t>(inst) >> 20; }
int32_t immU(uint32_t inst) { return static_cast<int32_t>(inst & 0xFFFFF000); }
int32_t immS(uint32_t inst) {
    return static_cast<int32_t>(((int32_t)(inst & 0xFE000000) >> 20) | ((inst >> 7) & 0x1F));
}
int32_t immB(uint32_t inst) {
    return (static_cast<int32_t>(inst & 0x80000000) >> 19) | ((inst & 0x80) << 4) |
        ((inst >> 20) & 0x7E0) | ((inst >> 7) & 0x1E);
}
int32_t immJ(uint32_t inst) {
    return (static_cast<int32_t>(inst & 0x80000000) >> 11) | (inst & 0xFF000) |
        ((inst >> 9) & 0x800) | ((inst >> 20) & 0x7FE);
}

Decoded decode(uint32_t inst) {
    Decoded d{};
    d.opcode = inst & 0x7F;
    d.rd = (inst >> 7) & 0x1F;
    d.rs1 = (inst >> 15) & 0x1F;
    d.rs2 = (inst >> 20) & 0x1F;
    d.funct3 = (inst >> 12) & 0x7;
    d.funct7 = (inst >> 25);
    switch (d.opcode) {
        case 0x37: d.immediate = immU(inst); break;
        case 0x23: d.immediate = immS(inst); break;
        case 0x17: d.immediate = immU(inst); break;
        case 0x13: d.immediate = immI(inst); break;
        case 0x03: d.immediate = immI(inst); break;
        case 0x63: d.immediate = immB(inst); break;
        case 0x67: d.immediate = immI(inst); break;
        case 0x6F: d.immediate = immJ(inst); break;
    }
    return d;
}
