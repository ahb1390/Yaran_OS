; isr_stubs.asm – simple ISR stubs (no macros)
section .text
extern isr_handler

%macro ISR_STUB 1
global isr_stub_%1
isr_stub_%1:
    pusha
    push dword %1
    call isr_handler
    add esp, 4
    popa
    iret
%endmacro

; exceptions 0-31
ISR_STUB 0
ISR_STUB 1
ISR_STUB 2
ISR_STUB 3
ISR_STUB 4
ISR_STUB 5
ISR_STUB 6
ISR_STUB 7
ISR_STUB 8
ISR_STUB 9
ISR_STUB 10
ISR_STUB 11
ISR_STUB 12
ISR_STUB 13
ISR_STUB 14
ISR_STUB 15
ISR_STUB 16
ISR_STUB 17
ISR_STUB 18
ISR_STUB 19
ISR_STUB 20
ISR_STUB 21
ISR_STUB 22
ISR_STUB 23
ISR_STUB 24
ISR_STUB 25
ISR_STUB 26
ISR_STUB 27
ISR_STUB 28
ISR_STUB 29
ISR_STUB 30
ISR_STUB 31

; IRQs 0-15 (mapped to 32-47)
ISR_STUB 32
ISR_STUB 33
ISR_STUB 34
ISR_STUB 35
ISR_STUB 36
ISR_STUB 37
ISR_STUB 38
ISR_STUB 39
ISR_STUB 40
ISR_STUB 41
ISR_STUB 42
ISR_STUB 43
ISR_STUB 44
ISR_STUB 45
ISR_STUB 46
ISR_STUB 47

section .data
global isr_stub_table
isr_stub_table:
    dd isr_stub_0
    dd isr_stub_1
    dd isr_stub_2
    dd isr_stub_3
    dd isr_stub_4
    dd isr_stub_5
    dd isr_stub_6
    dd isr_stub_7
    dd isr_stub_8
    dd isr_stub_9
    dd isr_stub_10
    dd isr_stub_11
    dd isr_stub_12
    dd isr_stub_13
    dd isr_stub_14
    dd isr_stub_15
    dd isr_stub_16
    dd isr_stub_17
    dd isr_stub_18
    dd isr_stub_19
    dd isr_stub_20
    dd isr_stub_21
    dd isr_stub_22
    dd isr_stub_23
    dd isr_stub_24
    dd isr_stub_25
    dd isr_stub_26
    dd isr_stub_27
    dd isr_stub_28
    dd isr_stub_29
    dd isr_stub_30
    dd isr_stub_31
    dd isr_stub_32
    dd isr_stub_33
    dd isr_stub_34
    dd isr_stub_35
    dd isr_stub_36
    dd isr_stub_37
    dd isr_stub_38
    dd isr_stub_39
    dd isr_stub_40
    dd isr_stub_41
    dd isr_stub_42
    dd isr_stub_43
    dd isr_stub_44
    dd isr_stub_45
    dd isr_stub_46
    dd isr_stub_47
