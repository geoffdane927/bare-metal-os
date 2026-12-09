.section .rodata.user_blob,"a"
.global user_blob_start
.global user_blob_end
user_blob_start:
    xorl %r12d,%r12d
1:
    movq $1,%rax
    leaq user_message(%rip),%rdi
    movq $(user_message_end-user_message),%rsi
    int $0x80
    movq $2,%rax
    int $0x80
    incl %r12d
    cmpl $5,%r12d
    jl 1b
    movq $4,%rax
    int $0x80
2:
    jmp 2b
user_message:
    .ascii "NovaOS ring-3 process says hello!\r\n"
user_message_end:
user_blob_end:
