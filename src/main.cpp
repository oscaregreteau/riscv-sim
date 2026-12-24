#include <cstdint>
#include <fstream>
#include <iostream>
#include <iterator>
#include <vector>

#include "cpu.h"
#include "memory.h"

int main(int argc, char* argv[]) {
    if (argc != 2) {
        printf("No command-line arguments passed.\n");
    }
    std::ifstream input(argv[1], std::ios::binary);
    if (!input) {
        std::cerr << "cannot open test.bin\n";
        return 1;
    }
    std::vector<uint8_t> bytes(std::istreambuf_iterator<char>(input), {});
    if (bytes.size() % 4 != 0) {
        std::cerr << "file size is not a multiple of 4\n";
        return 1;
    }

    std::vector<uint32_t> buffer(bytes.size() / 4);
    for (size_t i = 0; i < buffer.size(); i++) {
        buffer[i] = uint32_t(bytes[4 * i]) | uint32_t(bytes[4 * i + 1]) << 8 |
            uint32_t(bytes[4 * i + 2]) << 16 | uint32_t(bytes[4 * i + 3]) << 24;
    }
    Memory mem = resetMemory();
    loadProgram(mem, buffer);
    Hart hart;
    const uint32_t programEnd = buffer.size() * 4;
    while (!hart.halted && hart.pc < programEnd) {
        execute(fetch(hart.pc, mem), hart, mem);
    }
    if (!hart.halted) {
        std::cerr << "FAIL: program did not reach ecall\n";
        return 1;
    }

    const uint32_t a0 = hart.regs[10];
    std::cout << "a0 = " << a0 << "\n";

    if (a0 != 0) {
        return 1;
    }
    return 0;
}
