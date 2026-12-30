#include "cpu.h"

#include <cstdint>
#include <cstdlib>
#include <iostream>

#include "alu.h"
#include "decode.h"
#include "memory.h"
#include "muldiv.h"

Hart resetHart() {
    Hart hart{};
    return hart;
}

[[noreturn]] void illegalInstruction(uint32_t inst, uint32_t pc) {
    std::cerr << "illegal instruction 0x" << std::hex << inst << " at pc 0x" << pc << "\n";
    std::exit(1);
}

bool branch(uint32_t funct3, uint32_t au, uint32_t bu, uint32_t inst, Hart& hart) {
    int32_t a = static_cast<int32_t>(au);
    int32_t b = static_cast<int32_t>(bu);
    switch (funct3) {
        case 0x0: return au == bu;
        case 0x1: return au != bu;
        case 0x4: return a < b;
        case 0x5: return a >= b;
        case 0x6: return au < bu;
        case 0x7: return au >= bu;
        default: illegalInstruction(inst, hart.pc);
    }
    return false;
}

uint32_t fetch(uint32_t pc, const Memory& mem) {
    if (pc & 0x3) {
        std::cerr << "instruction address misaligned at pc 0x" << std::hex << pc << "\n";
        std::exit(1);
    }
    if (pc > MEM_SIZE - 4) {
        std::cerr << "fetch access fault at pc 0x" << std::hex << pc << "\n";
        std::exit(1);
    }
    return read32(pc, mem);
}

void execute(uint32_t inst, Hart& hart, Memory& mem) {
    Decoded d = decode(inst);
    uint32_t nextPc = hart.pc + 4;
    switch (d.opcode) {
        case 0x13: {
            bool isShift = (d.funct3 == 0x1 || d.funct3 == 0x5);
            if (isShift && d.funct7 != 0x0 && !(d.funct3 == 0x5 && d.funct7 == 0x20)) {
                illegalInstruction(inst, hart.pc);
            }
            bool alt = (d.funct3 == 0x5 && d.funct7 == 0x20);
            hart.regs[d.rd] =
                alu(d.funct3, alt, hart.regs[d.rs1], static_cast<uint32_t>(d.immediate));
            break;
        }
        case 0x33: {
            if (d.funct7 == 0x01) {  // M extension
                hart.regs[d.rd] = muldiv(d.funct3, hart.regs[d.rs1], hart.regs[d.rs2]);
            } else if (d.funct7 == 0x00 ||
                (d.funct7 == 0x20 && (d.funct3 == 0x0 || d.funct3 == 0x5))) {
                bool alt = (d.funct7 == 0x20);  // sub / sra
                hart.regs[d.rd] = alu(d.funct3, alt, hart.regs[d.rs1], hart.regs[d.rs2]);
            } else {
                illegalInstruction(inst, hart.pc);
            }
            break;
        }
        case 0x37: hart.regs[d.rd] = d.immediate; break;
        case 0x17: hart.regs[d.rd] = hart.pc + d.immediate; break;
        case 0x03: {
            if (d.funct3 == 0x3 || d.funct3 > 0x5) {
                illegalInstruction(inst, hart.pc);
            }
            hart.regs[d.rd] = loadMem(d.funct3, hart.regs[d.rs1], d.immediate, mem);
            break;
        }
        case 0x23:
            if (d.funct3 > 0x2) {
                illegalInstruction(inst, hart.pc);
            }
            storeMem(d.funct3, hart.regs[d.rs1], d.immediate, hart.regs[d.rs2], mem);
            break;
        case 0x63:
            if (branch(d.funct3, hart.regs[d.rs1], hart.regs[d.rs2], inst, hart)) {
                nextPc = hart.pc + d.immediate;
            }
            break;
        case 0x6F:
            hart.regs[d.rd] = hart.pc + 4;
            nextPc = hart.pc + d.immediate;
            break;
        case 0x67: {
            if (d.funct3 != 0x0) {
                illegalInstruction(inst, hart.pc);
            }
            uint32_t target = hart.regs[d.rs1] + d.immediate;
            hart.regs[d.rd] = hart.pc + 4;
            nextPc = target & ~1u;
        } break;
        case 0x0F:
            if (d.funct3 != 0x0) {
                illegalInstruction(inst, hart.pc);
            }
            break;
        case 0x73:
            if (inst != 0x00000073 && inst != 0x00100073) {
                illegalInstruction(inst, hart.pc);
            }
            hart.halted = true;
            break;
        default: illegalInstruction(inst, hart.pc);
    }
    hart.regs[0] = 0;  // x0 is hardwired to zero: undo any write to it
    hart.pc = nextPc;
}
