.section .text
.global _start
.type _start,@function
_start:
    cli
    call kmain
1:  hlt
    jmp 1b
