# NovaOS

NovaOS is an original x86-64 hobby operating system. This repository currently contains the **kernel foundation**; the graphical desktop is a later milestone.

## Kernel milestone

- Limine boot protocol with BIOS and UEFI ISO layout
- x86-64 freestanding C kernel
- COM1 serial diagnostics and a framebuffer splash
- Limine memory-map inspection and a page-aligned physical bump allocator
- Page-backed kernel bump heap
- IDT, legacy PIC remapping, and PIT timer interrupt
- Timer-paced cooperative background-task scheduler
- Built-in application registry and launch API
- Panic handling and freestanding utility routines

### Application and task model

The current application framework launches trusted built-in kernel callbacks as scheduled tasks. It demonstrates multiple background services and the app registry, but it is **not** a sandbox and does not yet load arbitrary ELF binaries or provide ring-3 process isolation. Those require page-table management, per-process address spaces, context switching, syscall entry, and an executable loader. See [docs/KERNEL_DESIGN.md](docs/KERNEL_DESIGN.md).

Callbacks run in kernel mode and must return quickly. This is an early development kernel, not a secure or production operating system.

## Build on Windows 10/11

The recommended Windows route is WSL2 with Ubuntu. Open an Ubuntu terminal and install the dependencies:

```sh
sudo apt update
sudo apt install -y build-essential gcc-x86-64-linux-gnu binutils-x86-64-linux-gnu xorriso git qemu-system-x86
```

Clone the repository in WSL2, then build and boot:

```sh
git clone https://github.com/geoffdane927/bare-metal-os.git
cd bare-metal-os
make CROSS=x86_64-linux-gnu- toolchain-check
make CROSS=x86_64-linux-gnu-
make CROSS=x86_64-linux-gnu- run
```

The first ISO build downloads the Limine binary bootloader source and builds its host utility. The build creates `build/novaos.iso`; QEMU opens it as a virtual CD. Serial kernel logs appear in the terminal.

If you already have an `x86_64-elf-` GCC/binutils cross-toolchain, simply run `make` and `make run`.

## Run in QEMU manually

```sh
qemu-system-x86_64 -M q35 -m 512M -cdrom build/novaos.iso -serial stdio -no-reboot -no-shutdown
```

## Layout

- `kernel/boot/` — Limine requests and boot handoff
- `kernel/arch/x86_64/` — CPU setup, IDT, PIC, and PIT
- `kernel/drivers/` — serial and framebuffer
- `kernel/mm/` — physical frame allocator and kernel heap
- `kernel/core/` — kernel entry, logging, panic, and utility routines
- `kernel/task/` — cooperative task scheduler
- `kernel/apps/` — built-in app registry and sample background services
- `include/` — shared kernel interfaces
- `docs/` — kernel architecture and roadmap

## Current limitations

No disk/filesystem driver, keyboard driver, network stack, USB, SMP, preemptive context switching, ring-3 user mode, ELF loader, or desktop shell is included yet. The physical allocator and heap are bump allocators and do not free memory. The interrupt table currently installs the PIT IRQ handler; CPU exception handlers are a next-step hardening task.

**Do not install this on physical hardware yet.** Test it in QEMU first. Physical boot support and hardware-driver coverage come later.

## License

Kernel code: MIT. Limine retains its upstream license in the downloaded `vendor/limine/` directory.
