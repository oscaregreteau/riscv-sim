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
void addi(decode d) { regs[d.rd] = regs[d.rs1] + d.immediate; }
void subi(decode d) { regs[d.rd] = regs[d.rs1] - d.immediate; }
void slli(decode d) { regs[d.rd] = regs[d.rs1] << (d.immediate & 0x1F); }
void srli(decode d) { regs[d.rd] = regs[d.rs1] >> (d.immediate & 0x1F); }
void srai(decode d) {
    regs[d.rd] = static_cast<uint32_t>(static_cast<int32_t>(regs[d.rs1]) >>
                                       (d.immediate & 0x1F));
}
void slti(decode d) {
    regs[d.rd] = (static_cast<int32_t>(regs[d.rs1]) < d.immediate) ? 1u : 0u;
}
void Xori(decode d) { regs[d.rd] = regs[d.rs1] ^ d.immediate; }
void Ori(decode d) { regs[d.rd] = regs[d.rs1] | d.immediate; }
void Andi(decode d) { regs[d.rd] = regs[d.rs1] & d.immediate; }
void sltiu(decode d) { regs[d.rd] = regs[d.rs1] < d.immediate ? 1u : 0u; }

void add(decode d) { regs[d.rd] = regs[d.rs1] + regs[d.rs2]; }
void sub(decode d) { regs[d.rd] = regs[d.rs1] - regs[d.rs2]; }
void sll(decode d) { regs[d.rd] = regs[d.rs1] << (regs[d.rs2] & 0x1F); }
void srl(decode d) { regs[d.rd] = regs[d.rs1] >> (regs[d.rs2] & 0x1F); }
void sra(decode d) {
    regs[d.rd] = static_cast<uint32_t>(static_cast<int32_t>(regs[d.rs1]) >>
                                       (regs[d.rs2] & 0x1F));
}
void slt(decode d) {
    regs[d.rd] =
        (static_cast<int32_t>(regs[d.rs1]) < static_cast<int32_t>(regs[d.rs2]))
            ? 1u
            : 0u;
}
void Xor(decode d) { regs[d.rd] = regs[d.rs1] ^ regs[d.rs2]; }
void Or(decode d) { regs[d.rd] = regs[d.rs1] | regs[d.rs2]; }
void And(decode d) { regs[d.rd] = regs[d.rs1] & regs[d.rs2]; }
void sltu(decode d) { regs[d.rd] = regs[d.rs1] < regs[d.rs2] ? 1u : 0u; }

int main() {
    decode d = decoder(number);
    switch (d.opcode) {
        case 0x13:
            switch (d.funct3) {
                case 0x0: addi(d); break;
                case 0x4: Xori(d); break;
                case 0x6: Ori(d); break;
                case 0x7: Andi(d); break;
                case 0x1:
                    switch (d.funct7) {
                        case 0x0: slli(d); break;
                        default: std::cout << "not implemented\n"; break;
                    }
                    break;
                case 0x5:
                    switch (d.funct7) {
                        case 0x0: srli(d); break;
                        case 0x20: srai(d); break;
                        default: std::cout << "not implemented\n"; break;
                    }
                    break;
                case 0x2: slti(d); break;
                case 0x3: sltiu(d); break;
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
                case 0x4:
                    switch (d.funct7) {
                        case 0x0: Xor(d); break;
                        default: std::cout << "not implemented\n"; break;
                    }
                    break;
                case 0x6:
                    switch (d.funct7) {
                        case 0x0: Or(d); break;
                        default: std::cout << "not implemented\n"; break;
                    }
                    break;
                case 0x7:
                    switch (d.funct7) {
                        case 0x0: And(d); break;
                        default: std::cout << "not implemented\n"; break;
                    }
                    break;
                case 0x1:
                    switch (d.funct7) {
                        case 0x0: sll(d); break;
                        default: std::cout << "not implemented\n"; break;
                    }
                    break;
                case 0x5:
                    switch (d.funct7) {
                        case 0x0: srl(d); break;
                        case 0x20: sra(d); break;
                        default: std::cout << "not implemented\n"; break;
                    }
                    break;
                case 0x2:
                    switch (d.funct7) {
                        case 0x0: slt(d); break;
                        default: std::cout << "not implemented\n"; break;
                    }
                    break;
                case 0x3:
                    switch (d.funct7) {
                        case 0x0: sltu(d); break;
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
