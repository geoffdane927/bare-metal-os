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

- COM1 serial output is used for early diagnostics, syscall write, and the interactive shell.
- The framebuffer driver draws the boot splash.
- The PS/2 keyboard driver handles set-1 make/break codes via IRQ1 and places translated ASCII characters into a small non-blocking queue. Extended keys and advanced keyboard layouts are not implemented.
- kernel/drivers/ps2_mouse.c enables the auxiliary PS/2 port and handles three-byte relative mouse packets on IRQ12. The shell's mouse command reports accumulated motion and button state.
- `kernel/drivers/pci.c` enumerates PCI configuration space.
- `kernel/drivers/blockdev.c` registers block devices and validates sector I/O requests.
- `kernel/drivers/ata_pio.c` detects the primary-master ATA device and implements LBA28 PIO reads/writes. The current implementation is single-device and polling-based.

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
- `kernel/task/syscall.c` implements the initial `int 0x80` ABI: serial write, yield, timer ticks, exit, and filesystem open/read/write/close.
- `kernel/task/elf.c` validates ELF64 headers and maps static `PT_LOAD` segments into a process address space. It supports simple static executables; it does not implement dynamic linking or relocations.
- `kernel/task/process.c` loads an ELF executable from an arbitrary VFS path, creates a user stack and a separate kernel syscall stack, then starts the program at ring 3. The boot demo prefers `/disk/demo.elf` and falls back to `/system/demo.elf`.
- Process exit returns to the scheduler, which runs cleanup and releases the task's kernel stack. The process cleanup destroys its address space and releases its syscall stack.

## Filesystems and storage

- `kernel/fs/vfs.c` provides the VFS interface, a volatile RAM filesystem for `/system`, `/home`, and `/tmp`, and a persistent `/disk` mount.
- `kernel/fs/novafs.c` implements NovaFS over the block-device API. It has a fixed superblock, bitmap, 64-entry inode table, root-level files, and four-sector (2 KiB) file capacity.
- NovaFS uses the first 16 MiB of the primary-master disk. The final sector is reserved for the block-device read/write self-test.
- The build creates `user/demo.S` as a standalone ELF64 executable and embeds the ELF image in the kernel. At boot, the VFS installs it as `/system/demo.elf`; the process loader then reads it back through the VFS. The ring-3 test program writes and reads a file under `/disk`.
- CI boots QEMU twice with the same disk image and checks that NovaFS recovers the filesystem on the second boot and the test file is still readable.

The filesystem is an early implementation, not a robust production disk format. It has no partition table, nested directories on disk, journaling, free-space compaction, checksums, or power-loss recovery. ATA access is polling-based and limited to one LBA28 device.

## Terminal

- `kernel/core/shell.c` implements a keyboard/serial-driven command shell with `help`, `ls`, `cat`, `touch`, `mkdir`, `write`, `exec`, `ps`, `apps`, `mem`, `uptime`, `pci`, and `clear`.
- The shell is a scheduled kernel task and currently prints through COM1 serial. It is not yet a framebuffer text console.

## Roadmap

1. Add partition support, safer filesystem recovery, larger files, directories, and broader storage controllers.
2. Load arbitrary executables from persistent storage and expand ELF support.
3. Expand process lifecycle, IPC, synchronization, and resource limits.
4. Add broader device drivers, USB, networking, and SMP.
5. Add a framebuffer text console, then build the graphical desktop after the kernel can load and manage real user programs.
