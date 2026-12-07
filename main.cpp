#include <cstdint>
#include <iostream>

int main() {
    uint32_t number = 0xFFF00093;
    uint32_t opcode = number&0x7F;
    if (opcode==0x33) {
        uint32_t funct7 = (number >> 25);
        if (funct7==0x0) {
            uint32_t rd = (number >> 7)&0x1F;
            uint32_t rs1 = (number >> 15)&0x1F;
            uint32_t rs2 = (number >> 20)&0x1F;
            std::cout << "x" << rd << "= x" << rs1 << " + x" << rs2 << std::endl;
        } else if (funct7==0x20) {
            uint32_t rd = (number >> 7)&0x1F;
            uint32_t rs1 = (number >> 15)&0x1F;
            uint32_t rs2 = (number >> 20)&0x1F;
            std::cout << "x" << rd << "= x" << rs1 << " - x" << rs2 << std::endl;
        }
    } else if (opcode==0x13) {
        uint32_t rd = (number >> 7)&0x1F;
        uint32_t funct3 = (number >> 12)&0x7;
        uint32_t rs1 = (number >> 15)&0x1F;
        int32_t immediate = static_cast<int32_t>(number) >> 20 ; 
        std::cout << "x" << rd << "= x" << rs1 << " + " << immediate << std::endl;
        
    }
        
    }



