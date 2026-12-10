# NovaOS

NovaOS is a modular, live x86 operating-system project. It is designed to boot from removable media without installing to or modifying the host computer's internal disk.

There are now two separate CPU targets:

- **Legacy 32-bit (i686):** Pentium III-class and newer 32-bit x86 PCs. This is the low-memory bring-up target, with a 128 MiB QEMU boot test.
- **Modern 64-bit (x86-64):** modern PCs, with the existing Limine kernel and broader kernel features.

A Pentium III cannot run the existing x86-64 kernel. Use the legacy ISO on that machine.

## Important status

The legacy image currently boots through GRUB/Multiboot2, writes to VGA text mode and serial, enumerates PCI devices, and provides a minimal polling text shell with PS/2 keyboard and serial input. It is an early hardware-bring-up image, **not yet a desktop or storage-capable OS**. USB, ATA, filesystems, and disk mounting still need to be implemented on the legacy path.

The modern x86-64 image includes a Limine BIOS/UEFI boot path, framebuffer splash, CPU exception handling, paging, heap, task scheduler, ring-3 ELF process support, VFS/RAM filesystem, a basic persistent NovaFS, primary-master ATA PIO, PCI enumeration, PS/2 keyboard/mouse, and a serial terminal shell. It is not yet a general-purpose OS.

## Build on Windows 10/11 using WSL2

Install Ubuntu in WSL2, then:

```sh
sudo apt update
sudo apt install -y build-essential gcc-x86-64-linux-gnu binutils-x86-64-linux-gnu gcc-multilib grub-pc-bin grub-common xorriso mtools git qemu-system-x86
git clone https://github.com/geoffdane927/bare-metal-os.git
cd bare-metal-os
```

### Build the Pentium III / legacy live ISO

```sh
make legacy-iso
```

Output: `build/novaos-legacy.iso`

Test it with 128 MiB RAM:

```sh
qemu-system-i386 -M pc -m 128M -cdrom build/novaos-legacy.iso -serial stdio
```

This image uses GRUB Multiboot2 and a 32-bit protected-mode kernel. It does not require x86-64, UEFI, SSE, or a graphics framebuffer. The current shell commands are help, pci, clear, and version.

### Build the modern x86-64 ISO

```sh
make CROSS=x86_64-linux-gnu- toolchain-check
make CROSS=x86_64-linux-gnu-
```

Output: `build/novaos.iso`

QEMU test:

```sh
make CROSS=x86_64-linux-gnu- run
```

The existing modern kernel's persistent disk test uses a QEMU IDE disk image. Do not connect a real disk to this test.

## Booting from removable media

Both ISO images are live boot images, not installers. When the legacy target gains storage support, the intended behavior is:

- boot and run entirely from the USB/CD boot medium;
- detect internal and external drives as data devices;
- never partition, format, or install to a drive automatically;
- mount detected filesystems read-only by default;
- require an explicit user action before enabling writes.

For now, the legacy ISO is suitable for testing the bootloader, text output, and PCI enumeration only. Do not use it to access or modify real disks yet. Writing an ISO to a USB stick with a tool such as Rufus is a separate operation and will erase the selected USB stick; choose the correct removable device.

## Modern kernel features

- Limine BIOS/UEFI boot
- COM1 serial diagnostics and framebuffer splash
- GDT, TSS, IDT, CPU exceptions, PIC, PIT
- Physical frame allocator, virtual memory, and kernel heap
- Preemptive scheduler and background tasks
- Ring-3 user mode, validated syscalls, and static ELF64 loader
- VFS, RAM filesystem, and basic persistent NovaFS
- Generic block-device interface and primary-master ATA PIO (LBA28)
- PCI enumeration and PS/2 keyboard/mouse
- Serial terminal shell and sample system monitor/clock tasks

The modern ATA implementation currently supports only one primary-master LBA28 device. NovaFS is intentionally small and is not a mature journaled filesystem. The modern image should continue to be tested in QEMU, not on valuable physical disks.

## Project layout

- `kernel/arch/x86_64/` — modern x86-64 CPU setup, interrupts, syscall and context-switch assembly
- `kernel/boot/` — Limine boot requests
- `kernel/core/` — kernel entry, logging, panic, shell
- `kernel/drivers/` — modern PCI, ATA, framebuffer, serial, PS/2
- `kernel/mm/` — physical memory, virtual memory, heap
- `kernel/fs/` — VFS and NovaFS
- `kernel/task/` — scheduler, processes, ELF loader, syscalls
- `legacy/` — independent 32-bit Multiboot2 bring-up kernel
- `include/` — modern kernel interfaces
- `user/` — modern ring-3 ELF test applications
- `docs/PORTABILITY.md` — portability goals, memory rules, and driver roadmap

## Driver roadmap

The driver plan is deliberately staged so legacy and modern machines can share portable device interfaces:

1. Complete legacy memory manager, interrupt handling, keyboard, and shell.
2. ATA PIO for legacy IDE controllers, then ATAPI optical drives.
3. USB 1.1 UHCI/OHCI for old PCs and USB mass-storage Bulk-Only Transport.
4. FAT12/16/32 and MBR partition discovery, read-only first.
5. USB 2.0 EHCI and USB 3.x xHCI for newer systems.
6. SATA AHCI and NVMe for modern systems.
7. Optional graphics, networking, audio, and desktop services.

PCI enumeration is not the same as having drivers for every PCI device. Each controller needs a real driver, including BAR mapping, interrupt handling, DMA constraints, and its device protocol.

## Safety

**Do not install NovaOS on a physical computer or use it on disks containing important data.** The legacy image is currently a read-only hardware bring-up kernel, but storage support is not implemented yet. The modern kernel contains a write-capable experimental filesystem and must remain in QEMU until storage safety and recovery are substantially improved.
