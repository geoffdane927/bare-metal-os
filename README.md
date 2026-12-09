# NovaOS

NovaOS is an original, modular x86-64 hobby operating system. The project is building a bootable kernel and a small user-mode execution environment before starting the graphical desktop.

## Current kernel

- Limine BIOS/UEFI boot and bootable ISO generation
- Freestanding x86-64 C and assembly kernel
- COM1 serial diagnostics and framebuffer boot splash
- Kernel GDT, 64-bit TSS, privilege-transition stack, and double-fault IST stack
- CPU exception stubs for vectors 0–31, with diagnostic reporting
- IDT, legacy PIC remapping, PIT timer, PS/2 keyboard IRQ driver, and PCI configuration-space enumeration
- ATA PIO primary-master driver and block-device registry with sector read/write verification
- ATA PIO primary-master driver and a generic block-device registry
- Physical frame bitmap allocator with allocation and release
- Reusable page-backed kernel heap
- 4 KiB virtual-memory mapping, translation, and isolated lower-half process address spaces
- NX page protection and CR0 write-protect support when available
- Preemptive stackful scheduler, per-task kernel stacks, task yield/exit, and slot reuse
- Ring-3 execution through IRET and a DPL3 int 0x80 syscall gate
- ELF64 executable loader for validated PT_LOAD segments
- Syscalls for serial output, yielding, timer ticks, exit, and RAM-filesystem file operations
- RAM VFS with directories, file descriptors, create/truncate, read, and write
- NovaFS persistent disk filesystem, mounted at /disk, with a sector bitmap, fixed inode table, and file read/write
- NovaFS persistent disk filesystem with a sector bitmap, inode table, and flat root directory; mounted at /disk
- User-mode CPU exceptions terminate the offending process instead of panicking the kernel
- Built-in kernel background services, an interactive serial/PS/2 command console, and an embedded ELF test application
- QEMU boot + user-process integration smoke test in GitHub Actions
- Successful CI runs publish a bootable NovaOS-bootable-ISO artifact

## Processes, tasks, and applications

Kernel tasks run as trusted ring-0 callbacks and are preempted by the PIT. They are not sandboxed. User processes run in ring 3 with a separate lower-half address space, a dedicated kernel stack, and validated user-memory checks at the syscall boundary. The current ELF loader loads the embedded /system/demo.elf from the RAM VFS. The ring-3 demo writes and reads /disk/message.txt through syscalls, exercising persistent storage, then exits and has its memory reclaimed.

The current process model is deliberately small: there is no dynamic linker, shared libraries, per-process file descriptor table, IPC, synchronization primitives, or general-purpose executable installation flow yet.

## Build on Windows 10/11

The recommended Windows route is WSL2 with Ubuntu. In an Ubuntu terminal, install build dependencies and run:

    sudo apt update
    sudo apt install -y build-essential gcc-x86-64-linux-gnu binutils-x86-64-linux-gnu xorriso git qemu-system-x86
    git clone https://github.com/geoffdane927/bare-metal-os.git
    cd bare-metal-os
    make CROSS=x86_64-linux-gnu- toolchain-check
    make CROSS=x86_64-linux-gnu-
    make CROSS=x86_64-linux-gnu- run

The first ISO build downloads and builds the Limine binary bootloader. The ISO is written to build/novaos.iso. QEMU also attaches build/novaos-disk.img as an IDE disk; it is created automatically the first time you run the VM. Kernel logs and the interactive shell appear in the terminal.

A successful GitHub Actions run also publishes a NovaOS-bootable-ISO artifact. Open the repository's Actions tab, select the latest successful Kernel build, and download the artifact.

## Project layout

- kernel/boot/ — bootloader requests and handoff
- kernel/arch/x86_64/ — CPU setup, GDT/TSS, exception stubs, IDT, PIC, PIT, user-mode entry, syscall entry
- kernel/drivers/ — serial, framebuffer, PS/2 keyboard, PCI enumeration, ATA PIO, and block devices
- kernel/mm/ — physical frames, virtual memory, and kernel heap
- kernel/core/ — kernel entry, logging, panic, utility routines
- kernel/task/ — context switching, scheduler, ELF loader, process creation, syscall dispatcher
- kernel/fs/ — RAM-backed VFS and persistent NovaFS
- kernel/apps/ — built-in app registry and sample services
- user/ — standalone user-mode ELF test program and linker script
- include/ — shared kernel interfaces
- docs/ — design notes and roadmap

## What is still missing

NovaOS is a working bootable hobby-kernel foundation, not yet a complete general-purpose operating system. The next kernel milestones are:

1. Harden NovaFS with crash recovery, checksums/journaling, directories, and safer metadata updates.
2. More robust process management, per-process file descriptors, IPC, synchronization, and resource limits.
3. PCI driver binding, additional disk controllers, and broader device support including USB and networking.
4. SMP/multicore support and further memory-management hardening.
5. A user-mode graphics stack and, after that, the modern desktop/window manager.

The kernel console accepts help, ls, cat, touch, mkdir, write, mem, uptime, pci, apps, run, and clear commands over the serial port or PS/2 keyboard. The RAM VFS remains available for system files, while NovaFS stores user files persistently on the attached IDE disk at /disk. The kernel still has no USB stack, network stack, SMP, or graphical desktop.

**Do not install this on physical hardware.** Keep testing in QEMU until storage, drivers, recovery paths, and broader hardware support are substantially more complete.
