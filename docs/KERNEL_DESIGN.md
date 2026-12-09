# NovaOS kernel design

## Boot and platform

Limine enters the kernel in x86-64 long mode. The kernel requests the memory map, HHDM offset, and first RGB framebuffer. The Limine request structures are isolated in `kernel/boot/requests.c`; shared protocol structures live in `include/limine.h`.

## Subsystems

- **Core:** entry point, logging, panic handling, and freestanding utility routines.
- **Architecture:** IDT setup, legacy PIC remapping, PIT programming, and CPU identification.
- **Drivers:** COM1 serial output and a basic 32-bit RGB framebuffer splash.
- **Memory:** a deliberately simple page-aligned physical bump allocator and a page-backed kernel bump heap.
- **Tasks:** a cooperative round-robin callback scheduler. PIT IRQ ticks provide the time base; each task is invoked when its interval expires.
- **Applications:** a registry of built-in kernel applications. Launching an app registers its service as a scheduled task.

## Safety and execution model

This is an early kernel, not a production OS. All current tasks and apps execute in ring 0 with shared address space. A bad callback can crash the whole kernel. Callbacks must return quickly; there is no preemptive context switch yet. The heap and physical allocator do not support freeing memory. There is no user-mode transition, process isolation, ELF loader, filesystem, keyboard, or storage driver.

## Next kernel milestones

1. Add exception handlers and a proper GDT/TSS with per-task kernel stacks.
2. Implement page-table management, frame freeing, and a general-purpose heap.
3. Add ring-3 user mode, syscall entry, preemptive context switching, and process lifecycle.
4. Add a VFS and an ELF64 loader so applications can be loaded from disk.
5. Add keyboard/storage drivers and then build the desktop/window manager on top.
