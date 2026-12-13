#include <cstdint>
#include <iostream>
#include <array>

int main() {
    std::array<int32_t, 32> regs{};
    auto write_reg = [&regs](uint32_t reg, int32_t value) {
        if (reg != 0) {
            regs[reg] = value;
        }
    };
    uint32_t number = 0x00500093;
    uint32_t opcode = number&0x7F;
    uint32_t funct7 = (number >> 25);
    uint32_t funct3 = (number >> 12)&0x7;
    uint32_t rd = (number >> 7)&0x1F;
    if (opcode==0x33) {
        uint32_t rd = (number >> 7)&0x1F;
        uint32_t rs1 = (number >> 15)&0x1F;
        uint32_t rs2 = (number >> 20)&0x1F;
        if (funct7==0x0 && funct3==0x0){ //add
            write_reg(rd, regs[rs1]+regs[rs2]);
            std::cout << "x" << rd << "=" << regs[rd] << std::endl;
        } else if (funct7==0x20 && funct3==0x0) { //sub
            write_reg(rd, regs[rs1]-regs[rs2]);
            std::cout << "x" << rd << "=" << regs[rd] << std::endl;
        }
    } else if (opcode==0x13 && funct3==0x0) {
        uint32_t rd = (number >> 7)&0x1F;
        uint32_t rs1 = (number >> 15)&0x1F;
        int32_t immediate = static_cast<int32_t>(number) >> 20 ;
        write_reg(rd, regs[rs1] + immediate);
        std::cout << "x" << rd << " = " << regs[rd] << std::endl;
    }
}



