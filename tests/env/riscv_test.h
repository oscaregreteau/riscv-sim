// clang-format off
// Minimal test environment for this simulator (replaces riscv-tests/env/p).
// No CSRs, no traps: a test ends with ecall and its result in a0.
#pragma once

#define RVTEST_RV32U .macro init; .endm
#define RVTEST_RV64U .macro init; .endm

#define TESTNUM gp

// Registers already start at zero in the simulator.
#define RVTEST_CODE_BEGIN       \
    .section .text.init;        \
    .globl _start;              \
_start:                         \
    li TESTNUM, 0;              \
    init;

#define RVTEST_CODE_END unimp

// a0 = 0 means success
#define RVTEST_PASS             \
    li a0, 0;                   \
    ecall

// a0 = number of the failing test case
#define RVTEST_FAIL             \
    mv a0, TESTNUM;             \
    bnez a0, 1f;                \
    li a0, -1;                  \
1:  ecall

#define RVTEST_DATA_BEGIN .align 4;
#define RVTEST_DATA_END
