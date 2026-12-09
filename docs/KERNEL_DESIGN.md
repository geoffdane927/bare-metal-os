# NovaOS kernel design

## Boot and CPU

NovaOS is a freestanding x86-64 kernel loaded by Limine.

- `kernel/boot/requests.c` owns Limine protocol requests.
- `kernel/arch/x86_64/gdt.c` and `gdt_load.S` install the kernel GDT and 64-bit TSS.
- `kernel/arch/x86_64/exceptions.S` normalizes exception entry for vectors 0–31.
- `kernel/arch/x86_64/exceptions.c` reports exception type, vector, error code, and RIP.
- Double fault uses a dedicated TSS IST stack.
- `kernel/arch/x86_64/interrupts.c` installs the IDT, PIC remap, and DPL3 syscall gate.
- `kernel/arch/x86_64/timer.c` programs the PIT at 100 Hz and requests scheduler preemption.
- `syscall_entry.S` saves the user register frame; `enter_user.S` performs the ring-3 IRET transition.

## Drivers

- COM1 serial output is used for early diagnostics and the initial syscall write target.
- The framebuffer driver draws the boot splash.
- The PS/2 keyboard driver handles set-1 make/break codes via IRQ1 and places translated ASCII characters into a small non-blocking queue. Extended keys and advanced keyboard layouts are not implemented.

## Memory

- `kernel/mm/pmm.c` maintains a physical-frame bitmap for the first 8 GiB of physical address space. It supports allocation and release.
- `kernel/mm/vmm.c` attaches to Limine's active page tables, maps and translates 4 KiB pages, and creates/destroys process address spaces. New process roots share the kernel's upper-half mappings and own lower-half user page tables.
- User address spaces own their mapped leaf frames; destroying a space reclaims user frames and page-table frames.
- NX is enabled through EFER when CPUID reports support. CR0.WP is enabled.
- `kernel/mm/heap.c` provides a small-object heap backed by physical pages. It supports free and block splitting; coalescing and multi-page allocations are not implemented.

## Tasks, processes, and syscalls

- `kernel/task/context_switch.S` saves and restores the callee-saved register set and stack pointer.
- `kernel/task/scheduler.c` runs stackful tasks with per-task kernel stacks. The PIT preempts a running task by switching back to the scheduler from the interrupt path.
- Each task can own a separate `vm_space_t`; the scheduler activates that address space while the task runs and restores the kernel root while scheduling other tasks.
- `kernel/task/syscall.c` implements the initial `int 0x80` ABI: write to serial, yield, read timer ticks, exit, and RAM-filesystem open/read/write/close.
- `kernel/fs/vfs.c` provides a small RAM-backed VFS with directory lookup, file descriptors, and bounded file storage. It is volatile and has no block-device backend yet.
- `kernel/task/process.c` creates a ring-3 demonstration process with a separate code page, user stack, and kernel syscall stack. The user test blob writes to serial, yields repeatedly, then exits.
- Task exit returns to the scheduler, which runs cleanup and releases the task's kernel stack. The process cleanup destroys its address space and releases its syscall stack.

This is a first user-mode implementation, not a mature process subsystem. There is no ELF loader, dynamic linker, general file descriptor table, IPC, or privilege-separated driver model yet.

## Roadmap to a general-purpose kernel

1. Add a block-device interface and persistent disk driver/filesystem.
2. Add an ELF64 loader and create processes from executable files.
3. Expand syscall validation, process lifecycle, IPC, synchronization, and resource limits.
4. Add PCI enumeration and broader device drivers, then networking and SMP.
5. Add a terminal and shell; build the graphical desktop only after the kernel can load and manage real user programs.
