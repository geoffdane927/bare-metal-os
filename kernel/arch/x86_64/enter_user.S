.section .text
.global enter_user_mode
.type enter_user_mode,@function
enter_user_mode:
    movw $0x1b,%ax
    movw %ax,%ds
    movw %ax,%es
    pushq $0x1b
    pushq %rsi
    pushfq
    popq %rax
    orq $0x200,%rax
    pushq %rax
    pushq $0x23
    pushq %rdi
    iretq
