# NovaOS portability and removable-media plan

## Product rules

- NovaOS is a live operating system. It boots from optical media or a USB device.
- It does not install itself, partition disks, format disks, or write to internal storage during boot.
- Discovered disks are data devices. They remain read-only until a user explicitly mounts a supported filesystem read-write.
- The modern x86-64 kernel and legacy i686 kernel are separate targets. A Pentium III cannot execute x86-64 instructions.
- A text console is the recovery interface. Graphics are optional and must never be required to reach a prompt.

## Hardware targets

| Target | CPU | RAM goal | Boot |
|---|---|---:|---|
| Legacy | i686 / Pentium III class | 128 MiB | BIOS, GRUB Multiboot2 |
| Modern | x86-64 | 512 MiB target | BIOS and UEFI |

The 128 MiB figure is a design target, not a verified minimum. The legacy image currently proves only the 32-bit boot path, VGA text output, serial output, and PCI configuration-space enumeration.

## Driver roadmap

1. PCI configuration-space enumeration and class-code discovery.
2. Legacy ATA PIO (primary/secondary channel, master/slave), then ATAPI optical drives.
3. USB 1.1 UHCI and OHCI host controllers for Pentium-era systems; USB mass-storage Bulk-Only Transport and FAT12/16/32 read-only first.
4. USB 2.0 EHCI and USB 3.x xHCI host controllers for newer systems.
5. SATA AHCI and NVMe for modern systems; keep legacy ATA as the low-memory fallback.
6. Partition discovery (MBR first, GPT later) and read-only filesystem mounts before any write support.
7. ACPI/APIC, network, audio, and graphics drivers only after boot, input, and storage are dependable.

PCI enumeration is not the same as a PCI driver. A controller is supported only after its BARs, interrupts, DMA constraints, and device-specific protocol are implemented and tested.

## Memory budget rules

- Build the legacy kernel as 32-bit i686 with no floating point/SSE requirement.
- Avoid heap allocation during early boot; use bounded static tables and small fixed-size buffers.
- Keep a text-mode VGA console and serial diagnostics.
- Make framebuffer graphics, sound, networking, and desktop services optional modules.
- Do not start user applications or background services until the memory manager and storage path are stable.
- Keep disk caches small and reclaimable; never reserve large fixed buffers at boot.

## Current status

The original NovaOS image is an x86-64 Limine kernel and cannot boot on a Pentium III. The legacy ISO target is a separate 32-bit GRUB image that currently proves the legacy CPU/boot path, VGA text output, serial output, and PCI configuration-space enumeration. It does not yet provide USB, disk, filesystem, or interactive shell support. Do not treat it as a finished daily-use OS.
