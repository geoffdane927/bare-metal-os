.set MB2_MAGIC, 0xE85250D6
.set MB2_ARCH, 0
.set MB2_HEADER_LEN, mb2_header_end - mb2_header
.set MB2_CHECKSUM, -(MB2_MAGIC + MB2_ARCH + MB2_HEADER_LEN)
.section .multiboot2, "a"
.align 8
mb2_header:
.long MB2_MAGIC
.long MB2_ARCH
.long MB2_HEADER_LEN
.long MB2_CHECKSUM
.short 0
.short 0
.long 8
mb2_header_end:
.section .bss
.align 16
stack_bottom:
.skip 16384
stack_top:
.section .text
.code32
.global _start
.type _start, @function
_start:
    cli
    mov $stack_top, %esp
    push %ebx
    push %eax
    call legacy_main
1:  hlt
    jmp 1b
.size _start, . - _start
