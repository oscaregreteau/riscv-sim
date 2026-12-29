# RISC-V Simulator

This is a simulator of the RISC-V instruction set (RV32I subset), written in C++.

## Usage

For now it can run sets of instructions written in RISC-V machine code, by putting them in program in main.cpp.\
The model has 64KiB of memory.
All 32 registers in decimal are printed when finished.
Uses the official RISC-V test set. Tests can be run with `make test`.
Based on Patterson, D. A., & Hennessy, J. L. _Computer Organization and Design RISC-V Edition: The Hardware Software Interface_. Morgan Kaufmann, 2017.

### Work in Progress

Future plans include adding the M extension, support for running programs compiled from C, and a Verilog implementation of the same core, verified against this simulator.
