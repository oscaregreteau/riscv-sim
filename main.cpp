#include <array>
#include <cstdint>
#include <iostream>

uint32_t pc = 0;
std::array<uint32_t, 4> program = {0x00500093, 0x00308113, 0x002081B3, 0x40118233};
uint32_t regs[32] = {};

struct decode {
    uint32_t opcode, rd, rs1, rs2, funct3, funct7;
    int32_t immediate;
};

int32_t immI(uint32_t inst) { return static_cast<int32_t>(inst) >> 20; }

decode decoder(uint32_t inst) {
    decode d{};
    d.opcode = inst & 0x7F;
    d.rd = (inst >> 7) & 0x1F;
    d.rs1 = (inst >> 15) & 0x1F;
    d.rs2 = (inst >> 20) & 0x1F;
    d.funct3 = (inst >> 12) & 0x7;
    d.funct7 = (inst >> 25);
    switch (d.opcode) {
        case 0x03:
        case 0x67:
        case 0x13: d.immediate = immI(inst); break;
    }
    return d;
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

void execute(uint32_t inst) {
    decode d = decoder(inst);
    switch (d.opcode) {
        case 0x13: {
            bool isShift = (d.funct3 == 0x1 || d.funct3 == 0x5);
            if (isShift && d.funct7 != 0x0 && !(d.funct3 == 0x5 && d.funct7 == 0x20)) {
                std::cout << "not implemented\n";
                break;
            }
            bool alt = (d.funct3 == 0x5 && d.funct7 == 0x20);
            regs[d.rd] = alu(d.funct3, alt, regs[d.rs1], static_cast<uint32_t>(d.immediate));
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
            regs[d.rd] = alu(d.funct3, alt, regs[d.rs1], regs[d.rs2]);
            break;
        }
        default: std::cout << "not implemented\n"; break;
    }
    regs[0] = 0;  // x0 is hardwired to zero: undo any write to it
}

int main() {
    while (pc / 4 < program.size()) {
        execute(program[pc / 4]);
        pc = pc + 4;
    }
    for (int r = 0; r < 32; r++) {
        std::cout << "x" << r << " = " << regs[r] << "\n";
    }
}
