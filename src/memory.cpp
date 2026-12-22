#include <cstdlib>
#include <iostream>

#include "memory.h"

Memory resetMemory() {
    Memory mem{};
    return mem;
}

void loadProgram(Memory& mem, const std::vector<uint32_t>& program) {
    if (program.size() > MEM_SIZE / 4) {
        std::cerr << "program too large: " << program.size() << " instructions\n";
        std::exit(1);
    }
    for (size_t i = 0; i < program.size(); i++) {
        uint32_t base = i * 4;  // each instruction takes 4 bytes
        mem.M[base] = program[i] & 0xFF;
        mem.M[base + 1] = (program[i] >> 8) & 0xFF;
        mem.M[base + 2] = (program[i] >> 16) & 0xFF;
        mem.M[base + 3] = (program[i] >> 24) & 0xFF;
    }
}

uint32_t read32(uint32_t addr, const Memory& mem) {
    return static_cast<uint32_t>(mem.M[addr]) | (static_cast<uint32_t>(mem.M[addr + 1]) << 8) |
        (static_cast<uint32_t>(mem.M[addr + 2]) << 16) |
        (static_cast<uint32_t>(mem.M[addr + 3]) << 24);
}

uint32_t loadMem(uint32_t funct3, uint32_t a, int32_t b, Memory& mem) {
    uint32_t addr = a + b;
    uint32_t size = 1u << (funct3 & 0x3);  // funct3[1:0]: 0 -> 1 byte, 1 -> 2, 2 -> 4
    if (addr > MEM_SIZE - size) {
        std::cerr << "load access fault at address 0x" << std::hex << addr << "\n";
        std::exit(1);
    }
    switch (funct3) {
        case 0x0: return static_cast<int8_t>(mem.M[addr]);
        case 0x1:
            return static_cast<int16_t>(
                mem.M[addr] | (static_cast<uint32_t>(mem.M[addr + 1]) << 8));
        case 0x2: return read32(addr, mem);
        case 0x4: return mem.M[addr];
        case 0x5: return (mem.M[addr] | (static_cast<uint32_t>(mem.M[addr + 1]) << 8));
    }
    return 0;  // unreachable: funct3 is validated in execute
}

void storeMem(uint32_t funct3, uint32_t base, int32_t imm, uint32_t data, Memory& mem) {
    uint32_t addr = base + imm;
    uint32_t size = 1u << funct3;  // 1, 2 or 4 bytes
    if (addr > MEM_SIZE - size) {
        std::cerr << "store access fault at address 0x" << std::hex << addr << "\n";
        std::exit(1);
    }
    for (uint32_t i = 0; i < size; i++) {
        mem.M[addr + i] = (data >> (8 * i)) & 0xFF;
    }
}

