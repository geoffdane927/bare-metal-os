# NovaOS kernel design

## Current architecture

The kernel is a freestanding x86-64 image loaded by Limine. Limine supplies the initial execution environment, memory map, HHDM offset, and optional framebuffer.

### Boot and CPU

- `kernel/boot/requests.c` owns Limine protocol requests.
- `kernel/arch/x86_64/boot.S` is the entry trampoline.
- `kernel/arch/x86_64/gdt.c` and `gdt_load.S` install the kernel GDT and 64-bit TSS.
- `kernel/arch/x86_64/exceptions.S` contains normalized exception stubs for vectors 0–31.
- `kernel/arch/x86_64/exceptions.c` reports the exception vector, error code, instruction pointer, CS and flags before halting.
- Double fault uses a dedicated TSS IST stack.
- `kernel/arch/x86_64/interrupts.c` installs the IDT and remaps the legacy PIC.
- `kernel/arch/x86_64/timer.c` programs the PIT at 100 Hz.

### Drivers

- COM1 serial output is used for early diagnostics.
- The framebuffer driver draws the boot splash.
- The PS/2 keyboard driver handles set-1 make/break codes via IRQ1 and places translated ASCII characters into a small non-blocking queue. Extended keys and advanced keyboard layouts are not implemented.

### Memory

- `kernel/mm/pmm.c` maintains a physical-frame bitmap for the first 8 GiB of physical address space. Usable frames can be allocated and returned.
- `kernel/mm/vmm.c` attaches to the page tables established by Limine and provides 4 KiB map, unmap, and translation operations for unused virtual ranges. It does not yet split huge pages, clone page-table roots, or implement per-process address spaces.
- `kernel/mm/heap.c` provides a small-object kernel heap backed by individual physical pages mapped through HHDM. It supports free and block splitting; coalescing and multi-page allocations are not implemented.

### Tasks and built-in apps

- `kernel/task/scheduler.c` is a stackful cooperative timer-paced scheduler. Each task owns a physical-page-backed kernel stack; `context_switch.S` saves/restores callee-saved registers and stack pointers, and tasks can yield with `task_yield()`. It is not yet preemptive.
- `kernel/apps/` contains a small registry used to launch built-in kernel services.
- Tasks execute in the same privileged address space. They are not processes and have no independent address spaces, stacks, permissions, or crash isolation.

## Roadmap to a general-purpose kernel

1. Add robust page-table splitting, page-table ownership, and address-space creation/destruction.
2. Replace cooperative callbacks with preemptive context switching and per-task kernel stacks.
3. Add ring-3 entry/exit, syscall ABI, process address spaces, and user-copy validation.
4. Add process lifecycle, scheduler synchronization, IPC, and resource reclamation.
5. Add a VFS, block-device interface, storage driver, and ELF64 loader.
6. Add a terminal, PCI enumeration, and broader device driver interfaces.
7. Add networking and SMP support.

A desktop shell should be built only after the kernel can safely create, schedule, isolate, and terminate user processes.
