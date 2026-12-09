.section .text
.global _start
.type _start,@function
_start:
    movq $1,%rax
    leaq message(%rip),%rdi
    movq $(message_end-message),%rsi
    int $0x80

    movabsq $0x0000005000000000,%rax
    movq (%rax),%rbx

    movq $4,%rax
    int $0x80
1:
    jmp 1b
message:
    .ascii "NovaOS user fault isolation test starting.\r\n"
message_end:
