# NovaOS

NovaOS is an original x86-64 hobby operating system. This repository is building a modular kernel first; the graphical desktop and end-user applications are later milestones.

## Kernel foundation

- Limine boot protocol and BIOS/UEFI bootable ISO
- x86-64 freestanding C and assembly kernel
- COM1 serial diagnostics and framebuffer splash
- Kernel-owned GDT and TSS, with a dedicated double-fault IST stack
- CPU exception gates for vectors 0–31 with register/error/RIP diagnostics
- IDT and legacy PIC remapping; PIT timer interrupt
- PS/2 keyboard interrupt driver with a small character queue
- Limine memory-map and HHDM integration
- Physical frame allocator with a bitmap, allocation and free
- Virtual-memory map, unmap, and address-translation API
- Page-backed kernel heap with reusable blocks and free
- Stackful cooperative timer-paced task scheduler with one kernel stack per task
- Built-in app registry and sample background services
- Panic path and freestanding utility routines
- GitHub Actions builds the kernel and bootable ISO

### Applications and tasks

The built-in app framework currently launches trusted kernel callbacks as scheduled tasks. Each task has its own kernel stack and can cooperatively yield to the scheduler. This is useful for testing the scheduler and service architecture, but it is **not** a sandbox and does not yet load arbitrary ELF binaries or provide ring-3 process isolation. Kernel callbacks must return quickly and must never block waiting for user input.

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

## Project layout

- `kernel/boot/` — bootloader requests and handoff
- `kernel/arch/x86_64/` — CPU setup, GDT/TSS, exception stubs, IDT, PIC, PIT
- `kernel/drivers/` — serial, framebuffer, and PS/2 keyboard
- `kernel/mm/` — physical frames, virtual memory, and kernel heap
- `kernel/core/` — kernel entry, logging, panic, utility routines
- `kernel/task/` — task scheduler
- `kernel/apps/` — built-in app registry and sample services
- `include/` — shared kernel interfaces
- `docs/` — design notes and roadmap

## What is not implemented yet

This is a functioning *kernel foundation*, not yet a complete general-purpose OS kernel. The next major milestones are preemptive context switching with per-task stacks, process address spaces, ring-3 entry and syscall handling, user-copy validation, a VFS, block-device and disk drivers, an ELF64 loader, networking, SMP, and IPC. The virtual-memory manager currently attaches to Limine's active page tables and can map previously unused 4 KiB virtual regions; it does not yet clone address spaces or split existing huge pages. The heap allocator currently handles individual allocations up to one page; large-object allocation and block coalescing are future improvements.

**Do not install this on physical hardware.** Test in QEMU until hardware support, memory protection, and recovery paths are substantially more complete.
