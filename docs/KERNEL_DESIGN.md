# NovaOS kernel design

## Boot and CPU

NovaOS is a freestanding x86-64 kernel loaded by Limine.

- kernel/boot/requests.c owns Limine protocol requests.
- kernel/arch/x86_64/gdt.c and gdt_load.S install the kernel GDT and 64-bit TSS.
- kernel/arch/x86_64/exceptions.S normalizes exception entry for vectors 0–31.
- kernel/arch/x86_64/exceptions.c reports exception type, vector, error code, instruction pointer, and page-fault address. Exceptions originating in ring 3 terminate that process; kernel exceptions panic.
- Double fault uses a dedicated TSS IST stack.
- kernel/arch/x86_64/interrupts.c installs the IDT, remaps the legacy PIC, and exposes the DPL3 syscall gate.
- kernel/arch/x86_64/timer.c programs the PIT at 100 Hz and requests scheduler preemption.
- syscall_entry.S saves the user register frame; enter_user.S performs the ring-3 IRET transition.

## Drivers

- COM1 serial output is used for early diagnostics, syscall write, and the interactive shell.
- `kernel/core/shell.c` implements a serial/keyboard command shell with help, ls, cat, touch, mkdir, write, apps, run, mem, uptime, pci, and clear.
- The framebuffer driver draws the boot splash.
- The PS/2 keyboard driver handles set-1 make/break codes via IRQ1 and places translated ASCII characters into a small non-blocking queue. Extended keys and advanced keyboard layouts are not implemented.
- The serial driver exposes non-blocking COM1 input so the same command console works from a terminal connected to QEMU's serial port.
- kernel/drivers/pci.c scans PCI configuration space and records device IDs, class codes, and BAR values for inspection.
- kernel/drivers/ata_pio.c exposes a primary-master ATA PIO disk through the block-device registry. The driver currently uses LBA28 and 512-byte sectors.

The console's pci command lists discovered PCI devices. This is enumeration only; no PCI BAR assignment, interrupt routing, or device-specific driver binding is implemented yet.

## Filesystems and block I/O

- kernel/drivers/blockdev.c provides a small block-device registry with bounded sector reads and writes.
- kernel/fs/novafs.c implements NovaFS, a persistent single-root filesystem with a sector bitmap, fixed inode table, and bounded file extents. It mounts the attached disk at /disk; it is intentionally simpler than FAT/ext2 and currently has no directories inside the disk volume.
- The RAM VFS remains the system filesystem and routes /disk paths to NovaFS. The QEMU boot test checks ATA detection, sector read/write, filesystem mount, and the ring-3 file round trip.

## Memory

- kernel/mm/pmm.c maintains a physical-frame bitmap for the first 8 GiB of physical address space. It supports allocation and release.
- kernel/mm/vmm.c attaches to Limine's active page tables, maps and translates 4 KiB pages, and creates/destroys process address spaces. New process roots share the kernel's upper-half mappings and own lower-half user page tables.
- User address spaces own their mapped leaf frames; destroying a space reclaims user frames and page-table frames.
- NX is enabled through EFER when CPUID reports support. CR0.WP is enabled.
- kernel/mm/heap.c provides a small-object heap backed by physical pages. It supports free and block splitting; coalescing and multi-page allocations are not implemented.

## Console, tasks, processes, and syscalls

- kernel/apps/console.c implements a small interactive kernel console with help, ls, cat, mem, ticks, apps, run, echo, and clear commands. It accepts input from COM1 or the PS/2 keyboard and uses the RAM VFS and app registry.

- kernel/task/context_switch.S saves and restores the callee-saved register set and stack pointer.
- kernel/task/scheduler.c runs stackful tasks with per-task kernel stacks. The PIT preempts a running task by switching back to the scheduler from the interrupt path. Completed task slots can be reused.
- Each task can own a separate vm_space_t; the scheduler activates that address space while the task runs and restores the kernel root while scheduling other tasks.
- kernel/task/elf.c validates ELF64 headers and PT_LOAD ranges, maps user pages, copies file-backed bytes, and enforces writable/executable segment flags.
- kernel/task/process.c loads the embedded /system/demo.elf from the RAM VFS, maps a user stack, and creates a ring-3 task with a dedicated kernel stack.
- kernel/task/syscall.c implements the initial int 0x80 ABI: serial write, yield, timer ticks, exit, and RAM-filesystem open/read/write/close. User buffers are checked against the active process mappings before kernel access.
- User-mode CPU exceptions are logged and terminate the current process. Kernel-mode exceptions remain fatal.
- Task exit returns to the scheduler, which runs cleanup and releases the task's kernel stack. Process cleanup destroys its address space and releases its syscall stack.
- kernel/fs/vfs.c provides a small RAM-backed VFS with directory lookup, file descriptors, and bounded file storage. The root RAM filesystem is volatile; /disk is backed by NovaFS on the ATA disk.

The integration demo writes a greeting through a ring-3 syscall, creates a file, writes data, yields, reopens and reads the file, prints the readback, and exits. GitHub Actions boots the ISO in QEMU and checks the serial log for these milestones.

This is a compact first user-mode implementation, not a mature process subsystem. It has no dynamic linker, shared libraries, per-process file descriptor table, IPC, synchronization primitives, or persistent storage.

## Roadmap to a general-purpose kernel

1. Harden NovaFS with recovery/journaling and add directory support.
2. Expand process lifecycle, per-process file descriptors, IPC, synchronization, and resource limits.
3. Add a kernel terminal and shell.
4. Add PCI enumeration and broader device drivers, then networking and SMP.
5. Build the user-mode graphics stack and graphical desktop after the process and storage layers are stable.
