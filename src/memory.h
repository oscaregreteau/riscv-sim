#pragma once
#include <cstdint>
#include <vector>

constexpr uint32_t MEM_SIZE = 65536;

struct Memory {
    uint8_t M[MEM_SIZE] = {};
};

Memory resetMemory();
void loadProgram(Memory& mem, const std::vector<uint32_t>& program);
uint32_t read32(uint32_t addr, const Memory& mem);
uint32_t loadMem(uint32_t funct3, uint32_t a, int32_t b, Memory& mem);
void storeMem(uint32_t funct3, uint32_t base, int32_t imm, uint32_t data, Memory& mem);
