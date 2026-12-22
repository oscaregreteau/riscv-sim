#include <cstdint>
#include <iostream>
#include <vector>

#include "memory.h"
#include "cpu.h"

int main() {
    const std::vector<uint32_t> program = {
        0x010000EF,  //  0: jal  x1, 16     -> x1 = 4, saute à 16
        0x00A00513,  //  4: addi x10, x0, 10  (exécuté après le retour)
        0x0100006F,  //  8: jal  x0, 16     -> saute à 24 (fin)
        0x00000013,  // 12: nop (jamais exécuté)
        0x00700593,  // 16: addi x11, x0, 7   (la « fonction »)
        0x00008067,  // 20: jalr x0, 0(x1)    -> retourne à 4
        0x00000013,  // 24: nop (fin)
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
