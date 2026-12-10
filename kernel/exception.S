.section .text

.global isr_common
.type isr_common, @function

isr_common:
    cli

    # Exception number
    movq (%rsp), %rdi
    # Error code
    movq 8(%rsp), %rsi

    andq $-16, %rsp

    call exception_handler

1:
    cli
    hlt
    jmp 1b


.macro ISR_NOERR num
    .global isr\num
    .type isr\num, @function

isr\num:
    pushq $0            # Dummy error code
    pushq $\num         # Exception number
    jmp isr_common
.endm

.macro ISR_ERR num
    .global isr\num
    .type isr\num, @function

isr\num:
    pushq $\num         # Exception number
    jmp isr_common
.endm


ISR_NOERR 0
ISR_NOERR 1
ISR_NOERR 2
ISR_NOERR 3
ISR_NOERR 4
ISR_NOERR 5
ISR_NOERR 6
ISR_NOERR 7
ISR_ERR 8
ISR_NOERR 9
ISR_ERR 10
ISR_ERR 11
ISR_ERR 12
ISR_ERR 13
ISR_ERR 14
ISR_NOERR 15
ISR_NOERR 16
ISR_ERR 17
ISR_NOERR 18
ISR_NOERR 19
ISR_NOERR 20
ISR_ERR 21
ISR_NOERR 22
ISR_NOERR 23
ISR_NOERR 24
ISR_NOERR 25
ISR_NOERR 26
ISR_NOERR 27
ISR_NOERR 28
ISR_ERR 29
ISR_ERR 30
ISR_NOERR 31


.section .data
.global exception_isr_table
exception_isr_table:
    .quad isr0
    .quad isr1
    .quad isr2
    .quad isr3
    .quad isr4
    .quad isr5
    .quad isr6
    .quad isr7
    .quad isr8
    .quad isr9
    .quad isr10
    .quad isr11
    .quad isr12
    .quad isr13
    .quad isr14
    .quad isr15
    .quad isr16
    .quad isr17
    .quad isr18
    .quad isr19
    .quad isr20
    .quad isr21
    .quad isr22
    .quad isr23
    .quad isr24
    .quad isr25
    .quad isr26
    .quad isr27
    .quad isr28
    .quad isr29
    .quad isr30
    .quad isr31
