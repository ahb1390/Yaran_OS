section .multiboot
align 8
header_start:
    dd 0x1BADB002
    dd 0x00000003
    dd -(0x1BADB002 + 0x00000003)

section .text
global _start
extern main

_start:
    mov esp, stack_top
    call main
    cli
    hlt

section .bss
align 16
stack_bottom:
    resb 65536            ; ★ 64 KB stack – enough for games
stack_top:
