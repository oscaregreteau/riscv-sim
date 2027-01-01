# RISC-V Simulator

This is a simulator of the RISC-V instruction set (RV32I subset), written in C++.

## Usage

Build the simulator, then give it a program:

```sh
make
./build/main program.bin
```

- `program.bin`: raw RISC-V machine code (not an ELF file), with a size that is a multiple of 4 bytes. It runs from address 0.
- The program must end with `ecall` (or `ebreak`).
- Output: the value of register `a0`, for example `a0 = 0`.
- Exit status: 0 if `a0` is 0, 1 otherwise or on error.
- Memory: 64 KiB.

Uses the official RISC-V test set. Tests can be run with `make test`.

Based on Patterson, D. A., & Hennessy, J. L. _Computer Organization and Design RISC-V Edition: The Hardware Software Interface_. Morgan Kaufmann, 2017.

### Work in Progress

- Running programs compiled from C
- A Verilog implementation of the same core, verified against this simulator
