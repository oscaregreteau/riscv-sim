#include <cstdint>
#include <iostream>
#include <vector>

#include "cpu.h"
#include "memory.h"

int main() {
    const std::vector<uint32_t> program = {
        0x010000EF,  //  0: jal  x1, 16     
        0x00A00513,  //  4: addi x10, x0, 10  
        0x0100006F,  //  8: jal  x0, 16     
        0x00000013,  // 12: nop 
        0x00700593,  // 16: addi x11, x0, 7   
        0x00008067,  // 20: jalr x0, 0(x1)    
        0x00000013,  // 24: nop 
    };
    Memory mem = resetMemory();
    loadProgram(mem, program);
    Hart hart;
    const uint32_t programEnd = program.size() * 4;  // first address after the program
    while (hart.pc < programEnd) {
        execute(fetch(hart.pc, mem), hart, mem);
    }
    for (int r = 0; r < 32; r++) {
        std::cout << "x" << r << " = " << hart.regs[r] << "\n";
    }
}
