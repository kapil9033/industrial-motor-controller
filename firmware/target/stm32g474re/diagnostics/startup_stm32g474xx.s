.syntax unified
.cpu cortex-m4
.thumb

.global Reset_Handler
.global Default_Handler

.extern main
.extern _estack
.extern _sidata
.extern _sdata
.extern _edata
.extern _sbss
.extern _ebss
.extern __preinit_array_start
.extern __preinit_array_end
.extern __init_array_start
.extern __init_array_end

.section .isr_vector,"a",%progbits
.align 2
.type g_pfnVectors, %object
g_pfnVectors:
    .word _estack
    .word Reset_Handler
    .word Default_Handler
    .word Default_Handler
    .word Default_Handler
    .word Default_Handler
    .word Default_Handler
    .word 0
    .word 0
    .word 0
    .word 0
    .word Default_Handler
    .word Default_Handler
    .word 0
    .word Default_Handler
    .word Default_Handler
    .space (114 * 4)
.size g_pfnVectors, . - g_pfnVectors

.section .text.Reset_Handler
.type Reset_Handler, %function
Reset_Handler:
    @ Cortex-M4 SCB_CPACR (0xE000ED88): grant full access to CP10/CP11.
    @ Hard-float C/C++ code requires the FPU before any call into main.
    ldr r0, =0xE000ED88
    ldr r1, [r0]
    ldr r2, =0x00F00000
    orrs r1, r1, r2
    str r1, [r0]
    @ Ensure the permission write completes before subsequent instructions.
    dsb sy
    isb sy

    @ Copy initialized data from flash to RAM.
    ldr r0, =_sidata
    ldr r1, =_sdata
    ldr r2, =_edata
    cmp r1, r2
    beq 1f
0:
    ldr r3, [r0], #4
    str r3, [r1], #4
    cmp r1, r2
    bne 0b
1:
    @ Clear zero-initialized RAM (.bss).
    ldr r0, =_sbss
    ldr r1, =_ebss
    movs r2, #0
    cmp r0, r1
    beq 2f
1:
    str r2, [r0], #4
    cmp r0, r1
    bne 1b
2:
    @ Run initialization functions after RAM/FPU setup, before main.
    @ r4/r5 are callee-saved registers, so constructor calls preserve the iterator.
    ldr r4, =__preinit_array_start
    ldr r5, =__preinit_array_end
.Lpreinit_loop:
    cmp r4, r5
    bhs .Linit_begin
    ldr r3, [r4], #4
    blx r3
    b .Lpreinit_loop
.Linit_begin:
    @ C++ global constructors (for example HallDecoder) live in .init_array.
    ldr r4, =__init_array_start
    ldr r5, =__init_array_end
.Linit_loop:
    cmp r4, r5
    bhs .Lmain
    ldr r3, [r4], #4
    blx r3
    b .Linit_loop
.Lmain:
    bl main
3:
    b 3b
.size Reset_Handler, . - Reset_Handler

.section .text.Default_Handler,"ax",%progbits
.type Default_Handler, %function
Default_Handler:
    @ Unhandled exception: stay here for debugger inspection.
    b Default_Handler
.size Default_Handler, . - Default_Handler
