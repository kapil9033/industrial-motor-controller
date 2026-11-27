.syntax unified
.cpu cortex-m4
.thumb

.global Reset_Handler
.global Default_Handler
.global _init
.global _fini

.extern main
.extern __libc_init_array
.extern _estack
.extern _sidata
.extern _sdata
.extern _edata
.extern _sbss
.extern _ebss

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
    bl __libc_init_array
    bl main
3:
    b 3b
.size Reset_Handler, . - Reset_Handler

.section .text._init,"ax",%progbits
.type _init, %function
_init:
    bx lr
.size _init, . - _init

.section .text._fini,"ax",%progbits
.type _fini, %function
_fini:
    bx lr
.size _fini, . - _fini

.section .text.Default_Handler,"ax",%progbits
.type Default_Handler, %function
Default_Handler:
    b Default_Handler
.size Default_Handler, . - Default_Handler
