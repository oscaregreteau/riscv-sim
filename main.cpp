#include <array>
#include <cstdint>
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

void execute(uint32_t inst, Hart& hart) {
    Decoded d = decode(inst);
    switch (d.opcode) {
        case 0x13: {
            bool isShift = (d.funct3 == 0x1 || d.funct3 == 0x5);
            if (isShift && d.funct7 != 0x0 && !(d.funct3 == 0x5 && d.funct7 == 0x20)) {
                std::cout << "not implemented\n";
                break;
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
                std::cout << "not implemented\n";
                break;
            }
            bool alt = (d.funct7 == 0x20);  // sub / sra
            hart.regs[d.rd] = alu(d.funct3, alt, hart.regs[d.rs1], hart.regs[d.rs2]);
            break;
        }
        case 0x37: hart.regs[d.rd] = d.immediate; break;
        case 0x17: hart.regs[d.rd] = hart.pc + d.immediate; break;
        default: std::cout << "not implemented\n"; break;
    }
    hart.regs[0] = 0;  // x0 is hardwired to zero: undo any write to it
}

int main() {
    Hart hart = resetHart();
    while (hart.pc / 4 < program.size()) {
        execute(program[hart.pc / 4], hart);
        hart.pc = hart.pc + 4;
    }
    for (int r = 0; r < 32; r++) {
        std::cout << "x" << r << " = " << hart.regs[r] << "\n";
    }
}
