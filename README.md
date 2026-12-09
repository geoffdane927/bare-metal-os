# NovaOS

NovaOS is an original x86-64 hobby operating system. This repository is building a modular kernel first; the graphical desktop and end-user applications are later milestones.

## Kernel foundation

- Limine BIOS/UEFI boot and bootable ISO
- x86-64 freestanding C and assembly kernel, targeted at baseline x86-64 CPUs
- COM1 serial diagnostics and framebuffer splash
- Kernel-owned GDT and 64-bit TSS, with a dedicated double-fault IST stack
- CPU exception gates for vectors 0–31 with diagnostic reporting
- IDT, legacy PIC remapping, PIT timer, and PS/2 keyboard IRQ driver
- Physical frame bitmap allocator with allocation and free
- Kernel heap with reusable blocks and free
- Virtual-memory mapping, translation, and per-process address spaces
- VFS with a RAM filesystem, directories, file descriptors, and read/write operations
- NX page protection and CR0 write-protect support when available
- Preemptive timer-driven scheduler, stackful task contexts, and per-task kernel stacks
- Ring-3 user mode, validated `int 0x80` syscalls, and process cleanup
- Built-in kernel services and a ring-3 test process
- QEMU boot smoke test in GitHub Actions; successful runs upload a bootable ISO

### Processes, tasks, and applications

The scheduler can preempt kernel tasks and user processes. Each scheduled task has its own kernel stack. User processes receive separate lower-half page tables while sharing only the kernel's higher-half mappings. The initial syscall ABI supports serial write, yield, timer ticks, exit, and RAM-filesystem open/read/write/close.

The built-in app registry still launches trusted kernel callbacks; those callbacks are not sandboxed. The ring-3 demo is a separate user-mode process that runs a small embedded test program. An ELF loader and general-purpose executable format are not implemented yet.

## Build on Windows 10/11

The recommended Windows route is WSL2 with Ubuntu. In an Ubuntu terminal:

```sh
sudo apt update
sudo apt install -y build-essential gcc-x86-64-linux-gnu binutils-x86-64-linux-gnu xorriso git qemu-system-x86
git clone https://github.com/geoffdane927/bare-metal-os.git
cd bare-metal-os
make CROSS=x86_64-linux-gnu- toolchain-check
make CROSS=x86_64-linux-gnu-
make CROSS=x86_64-linux-gnu- run
```

The first ISO build downloads and builds the Limine binary bootloader. The ISO is written to `build/novaos.iso`; QEMU boots it as a virtual CD and kernel logs appear in the terminal.

A successful GitHub Actions run also publishes a `NovaOS-bootable-ISO` artifact. Open the repository's **Actions** tab, select the latest successful **Kernel build**, and download the artifact.

## Project layout

- `kernel/boot/` — bootloader requests and handoff
- `kernel/arch/x86_64/` — CPU setup, GDT/TSS, exception stubs, IDT, PIC, PIT, user-mode entry, syscall entry
- `kernel/drivers/` — serial, framebuffer, and PS/2 keyboard
- `kernel/mm/` — physical frames, virtual memory, and kernel heap
- `kernel/core/` — kernel entry, logging, panic, utility routines
- `kernel/task/` — context switching, scheduler, syscall dispatcher, process demo
- `kernel/apps/` — built-in app registry and sample services
- `include/` — shared kernel interfaces
- `docs/` — design notes and roadmap

## Remaining kernel milestones

This is now a boot-tested kernel with preemptive scheduling and a working ring-3 syscall demonstration, but it is not yet a complete general-purpose kernel. Remaining major work includes:

1. Block-device interface, disk driver, and persistent filesystem.
2. ELF64 loader, dynamic process creation, and executable loading from storage.
3. More complete process lifecycle, IPC, synchronization, and resource limits.
4. Broader input, PCI enumeration, USB, networking, and SMP.
5. A kernel terminal and, later, the graphical desktop/window manager.

The current user process is an embedded test blob, not a loaded ELF file. The kernel has no persistent disk filesystem, network stack, USB stack, SMP, or desktop shell yet.

**Do not install this on physical hardware.** Continue testing in QEMU until storage, driver, and recovery paths are substantially more complete.
