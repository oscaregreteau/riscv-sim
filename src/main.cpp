#include <cstdint>
#include <iostream>
#include <vector>

#include "cpu.h"
#include "memory.h"

int main() {
        const std::vector<uint32_t> program = {
        0x0FF0000F,  
        0x00500513,  
        0x00000073,  
        0x00900513,  
    };
    Memory mem = resetMemory();
    loadProgram(mem, program);
    Hart hart;
    const uint32_t programEnd = program.size() * 4; 
    while (!hart.halted && hart.pc < programEnd) {
        execute(fetch(hart.pc, mem), hart, mem);
    }
    for (int r = 0; r < 32; r++) {
        std::cout << "x" << r << " = " << hart.regs[r] << "\n";
    }
}
