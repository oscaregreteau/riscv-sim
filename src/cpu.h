#pragma once
#include <cstdint>

#include "memory.h"

struct Hart {
    uint32_t pc = 0;
    uint32_t regs[32] = {};
    bool halted = false;
};

Hart resetHart();
bool branch(uint32_t funct3, uint32_t au, uint32_t bu, uint32_t inst, Hart& hart);
uint32_t fetch(uint32_t pc, const Memory& mem);
void execute(uint32_t inst, Hart& hart, Memory& mem);
