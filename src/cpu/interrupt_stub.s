global interrupt_common_stub

; Export all interrupt stubs
global isr_stub_0, isr_stub_1, isr_stub_2, isr_stub_3, isr_stub_4, isr_stub_5, isr_stub_6, isr_stub_7
global isr_stub_8, isr_stub_9, isr_stub_10, isr_stub_11, isr_stub_12, isr_stub_13, isr_stub_14, isr_stub_15
global isr_stub_16, isr_stub_17, isr_stub_18, isr_stub_19, isr_stub_20, isr_stub_21, isr_stub_22, isr_stub_23
global isr_stub_24, isr_stub_25, isr_stub_26, isr_stub_27, isr_stub_28, isr_stub_29, isr_stub_30, isr_stub_31
global isr_stub_32, isr_stub_33, isr_stub_34, isr_stub_35, isr_stub_36, isr_stub_37, isr_stub_38, isr_stub_39
global isr_stub_40, isr_stub_41, isr_stub_42, isr_stub_43, isr_stub_44, isr_stub_45, isr_stub_46, isr_stub_47

extern main_interrupt_handler

section .text

; Macro untuk exceptions tanpa error code
%macro ISR_NO_ERROR 1
isr_stub_%1:
    cli
    push dword 0        ; Dummy error code
    push dword %1       ; Interrupt number
    jmp interrupt_common_stub
%endmacro

; Macro untuk exceptions dengan error code
%macro ISR_ERROR 1
isr_stub_%1:
    cli
    push dword %1       ; Interrupt number
    jmp interrupt_common_stub
%endmacro

; Exception handlers (0-31)
ISR_NO_ERROR 0   ; Divide by zero
ISR_NO_ERROR 1   ; Debug
ISR_NO_ERROR 2   ; Non-maskable interrupt
ISR_NO_ERROR 3   ; Breakpoint
ISR_NO_ERROR 4   ; Overflow
ISR_NO_ERROR 5   ; Bound range exceeded
ISR_NO_ERROR 6   ; Invalid opcode
ISR_NO_ERROR 7   ; Device not available
ISR_ERROR    8   ; Double fault (with error code)
ISR_NO_ERROR 9   ; Coprocessor segment overrun
ISR_ERROR    10  ; Invalid TSS (with error code)
ISR_ERROR    11  ; Segment not present (with error code)
ISR_ERROR    12  ; Stack-segment fault (with error code)
ISR_ERROR    13  ; General protection fault (with error code)
ISR_ERROR    14  ; Page fault (with error code)
ISR_NO_ERROR 15  ; Reserved
ISR_NO_ERROR 16  ; x87 floating-point exception
ISR_ERROR    17  ; Alignment check (with error code)
ISR_NO_ERROR 18  ; Machine check
ISR_NO_ERROR 19  ; SIMD floating-point exception
ISR_NO_ERROR 20  ; Virtualization exception
ISR_ERROR    21  ; Control protection exception (with error code)
ISR_NO_ERROR 22  ; Reserved
ISR_NO_ERROR 23  ; Reserved
ISR_NO_ERROR 24  ; Reserved
ISR_NO_ERROR 25  ; Reserved
ISR_NO_ERROR 26  ; Reserved
ISR_NO_ERROR 27  ; Reserved
ISR_NO_ERROR 28  ; Reserved
ISR_NO_ERROR 29  ; Reserved
ISR_NO_ERROR 30  ; Reserved
ISR_NO_ERROR 31  ; Reserved

; Hardware interrupt handlers (32-47)
ISR_NO_ERROR 32  ; Timer
ISR_NO_ERROR 33  ; Keyboard
ISR_NO_ERROR 34  ; Cascade (never raised)
ISR_NO_ERROR 35  ; COM2
ISR_NO_ERROR 36  ; COM1
ISR_NO_ERROR 37  ; LPT2
ISR_NO_ERROR 38  ; Floppy
ISR_NO_ERROR 39  ; LPT1
ISR_NO_ERROR 40  ; CMOS RTC
ISR_NO_ERROR 41  ; Free
ISR_NO_ERROR 42  ; Free
ISR_NO_ERROR 43  ; Free
ISR_NO_ERROR 44  ; PS2 Mouse
ISR_NO_ERROR 45  ; FPU
ISR_NO_ERROR 46  ; Primary ATA
ISR_NO_ERROR 47  ; Secondary ATA

; Common interrupt handler stub
interrupt_common_stub:
    ; Save all general purpose registers
    pusha
    
    ; Save segment registers  
    push ds
    push es
    push fs
    push gs
    
    ; Load kernel data segment
    mov ax, 0x10   ; Kernel data segment selector
    mov ds, ax
    mov es, ax
    mov fs, ax
    mov gs, ax
    
    ; Call C interrupt handler
    ; Stack now contains (from top):
    ; gs, fs, es, ds, pusha registers, interrupt_number, error_code, eip, cs, eflags
    call main_interrupt_handler
    
    ; Restore segment registers
    pop gs
    pop fs
    pop es
    pop ds
    
    ; Restore general purpose registers
    popa
    
    ; Clean up error code and interrupt number from stack
    add esp, 8
    
    ; Return from interrupt
    iret



global isr_stub_48
isr_stub_48:
    push dword 0 ; Push 0 (syscall tidak punya error code)
    push dword 48 ; Push nomor interrupt (0x30)
    jmp interrupt_common_stub