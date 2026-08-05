; Yaran OS startup with Multiboot header
[BITS 32]

section .multiboot
align 8
multiboot_header:
    dd 0x1BADB002          ; magic
    dd 0x00000003          ; flags (align modules + memory info)
    dd -(0x1BADB002 + 0x00000003)  ; checksum

section .text
global _start
extern main

_start:
    mov esp, stack_top     ; set up 16KB stack
    call main              ; jump to kernel C code
    cli
    hlt

section .bss
align 16
stack_bottom:
    resb 16384             ; 16 KB stack
stack_top:
