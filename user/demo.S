.section .text
.global _start
.type _start,@function
_start:
    movq $1,%rax
    leaq greeting(%rip),%rdi
    movq $(greeting_end-greeting),%rsi
    int $0x80

    movq $5,%rax
    leaq file_path(%rip),%rdi
    movq $1,%rsi
    int $0x80
    movq %rax,%r13

    movq $8,%rax
    movq %r13,%rdi
    leaq file_payload(%rip),%rsi
    movq $(file_payload_end-file_payload),%rdx
    int $0x80

    movq $6,%rax
    movq %r13,%rdi
    int $0x80

    movq $2,%rax
    int $0x80

    movq $10,%rax
    int $0x80

    movq $9,%rax
    movq $3,%rdi
    int $0x80

    movq $5,%rax
    leaq file_path(%rip),%rdi
    xorq %rsi,%rsi
    int $0x80
    movq %rax,%r13

    movq $7,%rax
    movq %r13,%rdi
    movabsq $0x00007fffffffd100,%rsi
    movq $(file_payload_end-file_payload),%rdx
    int $0x80
    movq %rax,%r14

    movq $6,%rax
    movq %r13,%rdi
    int $0x80

    movq $1,%rax
    movabsq $0x00007fffffffd100,%rdi
    movq %r14,%rsi
    int $0x80

    movq $4,%rax
    int $0x80
1:
    jmp 1b
greeting:
    .ascii "NovaOS ELF user process says hello!\r\n"
greeting_end:
file_path:
    .asciz "/disk/message.txt"
file_payload:
    .ascii "ELF loader + VFS readback passed!\r\n"
file_payload_end:
