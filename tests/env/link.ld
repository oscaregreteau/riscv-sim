/* The simulator loads the binary at address 0 and starts at pc = 0 */
OUTPUT_ARCH("riscv")
ENTRY(_start)

/* separate segments, avoids the linker's RWX warning */
PHDRS
{
    text PT_LOAD FLAGS(5); /* R X */
    data PT_LOAD FLAGS(6); /* RW */
}

SECTIONS
{
    . = 0;
    .text : { *(.text.init) *(.text .text.*) } :text
    .data : {
        *(.rodata .rodata.* .data .data.* .sdata .sdata.*)
        . = ALIGN(4); /* main.cpp requires a size multiple of 4 */
    } :data
    .bss : { *(.sbss .sbss.* .bss .bss.*) } :data

    ASSERT(. <= 64K, "test does not fit in the simulator memory")
}
