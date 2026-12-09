# NovaOS

NovaOS is an original x86-64 hobby operating system. This repository is building a modular kernel first; the graphical desktop and end-user applications are later milestones.

## Kernel foundation

- Limine BIOS/UEFI boot and bootable ISO
- x86-64 freestanding C and assembly kernel, targeted at baseline x86-64 CPUs
- COM1 serial diagnostics and framebuffer splash
- Kernel-owned GDT and 64-bit TSS, with a dedicated double-fault IST stack
- CPU exception gates for vectors 0–31 with diagnostic reporting
- IDT, legacy PIC remapping, PIT timer, and PS/2 keyboard IRQ driver
- PCI device enumeration
- Physical frame bitmap allocator with allocation and free
- Kernel heap with reusable blocks and free
- Virtual-memory mapping, translation, and isolated process address spaces
- VFS with an in-memory system filesystem and a persistent `/disk` mount
- Generic block-device API and primary-master ATA PIO driver (LBA28)
- NovaFS persistent filesystem with metadata, file allocation, and sector I/O
- Static ELF64 `PT_LOAD` loader for user processes
- NX page protection and CR0 write-protect support when available
- Preemptive timer-driven scheduler, stackful task contexts, and per-task kernel stacks
- Ring-3 user mode and validated `int 0x80` syscalls
- Process exit cleanup that reclaims user pages and kernel stacks
- Keyboard-driven serial terminal shell
- QEMU CI tests for boot, user-mode file I/O, and disk persistence across a second boot

### Processes, tasks, and applications

The scheduler can preempt kernel tasks and user processes. Each scheduled task has its own kernel stack and address space. User processes receive separate lower-half page tables while sharing only the kernel's higher-half mappings.

The syscall ABI currently supports serial write, yield, timer ticks, exit, and filesystem open/read/write/close. The kernel builds a standalone ELF64 test executable, installs it as `/system/demo.elf` in RAM and `/disk/demo.elf` on persistent storage, loads its loadable segments into user memory, and runs it at ring 3. The test program writes a file to `/disk/message.txt`, reads it back, yields to the scheduler, and exits.

The built-in app registry still launches trusted kernel callbacks; those callbacks are not sandboxed. The ELF loader supports simple static executables with loadable segments; dynamic linking, relocations, shared libraries, arguments/environment, and loading arbitrary programs from disk are not implemented yet.

### Storage limits

The current ATA driver supports one primary-master LBA28 device. NovaFS uses the first 16 MiB, a fixed metadata layout, 64 root-directory entries, and files up to 2 KiB. It has no partition table support, subdirectories, journaling, or power-loss recovery. The VFS RAM filesystem remains volatile; NovaFS files under `/disk` persist on the attached disk image.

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

The first ISO build downloads and builds the Limine binary bootloader. The ISO is written to `build/novaos.iso`; QEMU boots it as a virtual CD and attaches `build/novaos-disk.img` as a persistent IDE disk. Kernel logs and the shell prompt appear in the terminal, while keyboard input is sent to the QEMU window. The disk image is retained between `make run` launches; `make clean` removes it with the rest of `build/`.

A successful GitHub Actions run publishes a `NovaOS-bootable-ISO` artifact. Open the repository's **Actions** tab, select the latest successful **Kernel build**, and download the artifact.

### Shell commands

Type `help` at the NovaOS prompt. Available commands include:

- `ls /` and `ls /disk`
- `cat /system/motd.txt` or `cat /disk/message.txt`
- `touch /disk/notes.txt`
- `write /disk/notes.txt hello from NovaOS`
- `mkdir /home/projects`
- `apps`, `ps`, `exec /disk/demo.elf`, `mem`, `uptime`, `pci`, and `clear`

## Project layout

- `kernel/boot/` — bootloader requests and handoff
- `kernel/arch/x86_64/` — CPU setup, GDT/TSS, exception stubs, IDT, PIC, PIT, user-mode entry, syscall entry
- `kernel/drivers/` — serial, framebuffer, PS/2 keyboard, PCI, block-device registry, ATA PIO
- `kernel/mm/` — physical frames, virtual memory, and kernel heap
- `kernel/fs/` — VFS, RAM filesystem, and persistent NovaFS
- `kernel/core/` — kernel entry, logging, panic, utility routines, terminal shell
- `kernel/task/` — context switching, scheduler, syscall dispatcher, ELF loader, process management
- `kernel/apps/` — built-in app registry and sample services
- `user/` — standalone user-mode ELF test program and linker script
- `include/` — shared kernel interfaces
- `docs/` — design notes and roadmap

## Remaining kernel milestones

NovaOS now boots in QEMU, preempts tasks, runs ELF user code, provides a RAM VFS and persistent disk filesystem, and has a working command shell. It is not yet a complete general-purpose kernel. Remaining major work includes:

1. Partition support, safer storage recovery, larger files, directories, and broader disk/controller support.
2. Loading arbitrary executables from persistent storage and fuller ELF support.
3. More complete process lifecycle, IPC, synchronization, and resource limits.
4. Broader device drivers, USB, networking, and SMP.
5. A framebuffer text console and, later, the graphical desktop/window manager.

**Do not install this on physical hardware.** Continue testing in QEMU until storage, driver, and recovery paths are substantially more complete.
