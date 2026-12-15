#include <array>
#include <cstdint>
#include <cstdlib>
#include <iostream>

std::array<uint32_t, 1> program = {0x12345037};
struct Decoded {
    uint32_t opcode, rd, rs1, rs2, funct3, funct7;
    int32_t immediate;
};

int32_t immI(uint32_t inst) { return static_cast<int32_t>(inst) >> 20; }
int32_t immU(uint32_t inst) { return static_cast<int32_t>(inst & 0xFFFFF000); }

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
        case 0x17: d.immediate = immU(inst); break;
        case 0x13: d.immediate = immI(inst); break;
        case 0x03: d.immediate = immI(inst); break;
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
        case 0x2:
            return static_cast<uint32_t>(mem.M[addr]) |
                (static_cast<uint32_t>(mem.M[addr + 1]) << 8) |
                (static_cast<uint32_t>(mem.M[addr + 2]) << 16) |
                (static_cast<uint32_t>(mem.M[addr + 3]) << 24);
        case 0x4: return mem.M[addr];
        case 0x5: return (mem.M[addr] | (static_cast<uint32_t>(mem.M[addr + 1]) << 8));
    }
    return 0;  // unreachable: funct3 is validated in execute
}

[[noreturn]] void illegalInstruction(uint32_t inst, uint32_t pc) {
    std::cerr << "illegal instruction 0x" << std::hex << inst << " at pc 0x" << pc << "\n";
    std::exit(1);
}

void execute(uint32_t inst, Hart& hart, Memory& mem) {
    Decoded d = decode(inst);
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
            // valid loads: lb(0) lh(1) lw(2) lbu(4) lhu(5); 3, 6, 7 are reserved
            if (d.funct3 == 0x3 || d.funct3 > 0x5) {
                illegalInstruction(inst, hart.pc);
            }
            hart.regs[d.rd] = loadMem(d.funct3, hart.regs[d.rs1], d.immediate, mem);
            break;
        }
        default: illegalInstruction(inst, hart.pc);
    }
    hart.regs[0] = 0;  // x0 is hardwired to zero: undo any write to it
}

int main() {
    Memory mem = resetMemory();
    Hart hart = resetHart();
    while (hart.pc / 4 < program.size()) {
        execute(program[hart.pc / 4], hart, mem);
        hart.pc = hart.pc + 4;
    }
    for (int r = 0; r < 32; r++) {
        std::cout << "x" << r << " = " << hart.regs[r] << "\n";
    }
}
