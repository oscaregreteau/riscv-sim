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
    }
    return d;
}

struct Hart {
    uint32_t pc = 0;
    uint32_t regs[32] = {};
};

Hart resetHart() {
    Hart hart{};
    return hart;
}

constexpr uint32_t MEM_SIZE = 65536;

struct Memory {
    uint8_t M[MEM_SIZE] = {};
};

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

uint32_t alu(uint32_t funct3, bool alt, uint32_t a, uint32_t b) {
    switch (funct3) {
        case 0x0: return alt ? a - b : a + b;
        case 0x1: return a << (b & 0x1F);
        case 0x2: return (static_cast<int32_t>(a) < static_cast<int32_t>(b)) ? 1u : 0u;
        case 0x3: return a < b ? 1u : 0u;
        case 0x4: return a ^ b;
        case 0x5:
            return alt ? static_cast<uint32_t>(static_cast<int32_t>(a) >> (b & 0x1F))
                       : a >> (b & 0x1F);
        case 0x6: return a | b;
        case 0x7: return a & b;
    }
    return 0;  // other operations not migrated yet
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

uint32_t branch(uint32_t funct3, uint32_t rs1, uint32_t rs2, int32_t imm, Hart& hart) {
    switch (funct3) {
        case 0x0:
            if (rs1 == rs2) {
                return hart.pc + imm;
            }
            break;
        case 0x1:
            if (rs1 != rs2) {
                return hart.pc + imm;
            }
            break;
        case 0x4:
            if (static_cast<int32_t>(rs1) < static_cast<int32_t>(rs2)) {
                return hart.pc + imm;
            }
            break;
        case 0x5:
            if (static_cast<int32_t>(rs1) >= static_cast<int32_t>(rs2)) {
                return hart.pc + imm;
            }
            break;
        case 0x6:
            if (rs1 < rs2) {
                return hart.pc + imm;
            }
            break;
        case 0x7:
            if (rs1 >= rs2) {
                return hart.pc + imm;
            }
            break;
    }
    return hart.pc + 4;
}
[[noreturn]] void illegalInstruction(uint32_t inst, uint32_t pc) {
    std::cerr << "illegal instruction 0x" << std::hex << inst << " at pc 0x" << pc << "\n";
    std::exit(1);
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
            bool funct7ok =
                d.funct7 == 0x0 || (d.funct7 == 0x20 && (d.funct3 == 0x0 || d.funct3 == 0x5));
            if (!funct7ok) {
                illegalInstruction(inst, hart.pc);
            }
            bool alt = (d.funct7 == 0x20);  // sub / sra
            hart.regs[d.rd] = alu(d.funct3, alt, hart.regs[d.rs1], hart.regs[d.rs2]);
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
        case 0x23: {
            storeMem(d.funct3, hart.regs[d.rs1], d.immediate, hart.regs[d.rs2], mem);
            break;
        }
        case 0x63: {
            if (d.funct3 == 0x2 || d.funct3 == 0x3) {
                illegalInstruction(inst, hart.pc);
            } else {
                nextPc = branch(d.funct3, hart.regs[d.rs1], hart.regs[d.rs2], d.immediate, hart);
                break;
            }
        }
        default: illegalInstruction(inst, hart.pc);
    }
    hart.regs[0] = 0;  // x0 is hardwired to zero: undo any write to it
    hart.pc = nextPc;
}

int main() {
    const std::vector<uint32_t> program = {
        0xFFF00093,                          // addi x1, x0, -1
        0x00100113,                          // addi x2, x0, 1
        0x00151513, 0x00108463, 0x00156513,  // beq  x1,x1  taken
        0x00151513, 0x00208463, 0x00156513,  // beq  x1,x2  not taken
        0x00151513, 0x00209463, 0x00156513,  // bne  x1,x2  taken
        0x00151513, 0x00109463, 0x00156513,  // bne  x1,x1  not taken
        0x00151513, 0x0020C463, 0x00156513,  // blt  x1,x2  taken
        0x00151513, 0x0020D463, 0x00156513,  // bge  x1,x2  not taken
        0x00151513, 0x0020E463, 0x00156513,  // bltu x1,x2  not taken
        0x00151513, 0x0020F463, 0x00156513   // bgeu x1,x2  taken
    };
    Memory mem = resetMemory();
    loadProgram(mem, program);
    Hart hart = resetHart();
    const uint32_t programEnd = program.size() * 4;  // first address after the program
    while (hart.pc < programEnd) {
        execute(fetch(hart.pc, mem), hart, mem);
    }
    for (int r = 0; r < 32; r++) {
        std::cout << "x" << r << " = " << hart.regs[r] << "\n";
    }
}
