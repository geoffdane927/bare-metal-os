# NovaOS kernel design

## Current architecture

The kernel is a freestanding x86-64 image loaded by Limine. Limine supplies the initial execution environment, memory map, HHDM offset, and optional framebuffer.

### Boot and CPU

- `kernel/boot/requests.c` owns Limine protocol requests.
- `kernel/arch/x86_64/boot.S` is the entry trampoline.
- `kernel/arch/x86_64/exceptions.S` contains normalized exception stubs for vectors 0–31.
- `kernel/arch/x86_64/exceptions.c` reports the exception vector, error code, instruction pointer, CS and flags before halting.
- `kernel/arch/x86_64/interrupts.c` installs the IDT and remaps the legacy PIC.
- `kernel/arch/x86_64/timer.c` programs the PIT at 100 Hz.

The bootloader-provided GDT and selectors are still relied upon. A kernel-owned GDT/TSS and IST-backed double-fault stack are required before treating exception handling as hardened.

### Memory

- `kernel/mm/pmm.c` maintains a physical-frame bitmap for the first 8 GiB of physical address space. Usable frames can be allocated and returned.
- `kernel/mm/heap.c` provides a small-object kernel heap backed by individual physical pages mapped through HHDM. It supports free and block splitting; coalescing and multi-page allocations are not implemented.
- The virtual-memory manager and page-table API are not implemented. The kernel relies on the mappings established by Limine.

### Tasks and built-in apps

- `kernel/task/scheduler.c` is a cooperative timer-paced callback scheduler.
- `kernel/apps/` contains a small registry used to launch built-in kernel services.
- Tasks execute in the same privileged address space. They are not processes and have no independent address spaces, stacks, permissions, or crash isolation.

## Roadmap to a general-purpose kernel

1. Own the GDT/TSS, add per-CPU state and an IST stack for double faults.
2. Add page-table management, virtual mapping APIs, and guarded kernel stacks.
3. Replace cooperative callbacks with preemptive context switching and per-task stacks.
4. Add ring-3 entry/exit, syscall ABI, process address spaces, and user-copy validation.
5. Add a VFS, block-device interface, storage driver, and ELF64 loader.
6. Add keyboard/input, console, PCI enumeration, and device driver interfaces.
7. Add SMP, synchronization primitives, IPC, process lifecycle, and resource reclamation.

A desktop shell should be built only after the kernel can safely create, schedule, isolate, and terminate user processes.
