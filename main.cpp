#include <cstdint>
#include <iostream>

uint32_t number = 0x00108133;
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
void addi(decode d) {
    regs[d.rd] = regs[d.rs1] + d.immediate;
    std::cout << "x" << d.rd << " = " << regs[d.rd] << '\n';
}

void add(decode d) {
    regs[d.rd] = regs[d.rs1] + regs[d.rs2];
    std::cout << "x" << d.rd << " = " << regs[d.rd] << '\n';
}
void sub(decode d) {
    regs[d.rd] = regs[d.rs1] - regs[d.rs2];
    std::cout << "x" << d.rd << " = " << regs[d.rd] << '\n';
}
int main() {
    decode d = decoder(number);
    switch (d.opcode) {
        case 0x13:
            switch (d.funct3) {
                case 0x0: addi(d); break;
                default: std::cout << "not implemented\n"; break;
            }
            break;
        case 0x33:
            switch (d.funct3) {
                case 0x0:
                    switch (d.funct7) {
                        case 0x0: add(d); break;
                        case 0x20: sub(d); break;
                        default: std::cout << "not implemented\n"; break;
                    }
                    break;
                default: std::cout << "not implemented\n"; break;
            }
            break;

        default: std::cout << "not implemented\n"; break;
    }
    regs[0] = 0;  // x0 is hardwired to zero: undo any write to it
}
