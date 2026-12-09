# NovaOS

NovaOS is an original x86-64 hobby operating system. This repository currently contains the **kernel foundation**; the graphical desktop is a later milestone.

## Kernel milestone

- Limine boot protocol (BIOS and UEFI through Limine)
- x86-64 freestanding C kernel
- Serial diagnostics (COM1) and framebuffer initialization
- Limine memory-map inspection and a simple page-aligned physical-frame allocator
- Kernel heap allocator
- IDT, PIC remapping, and PIT timer interrupt
- Cooperative kernel task scheduler with timer-driven ticks
- Built-in application registry and launch/stop API
- Panic and basic kernel utility routines

### Important execution model

The task and application framework in this milestone runs trusted kernel-mode callbacks. It is useful for built-in apps and background services, but it is **not** a sandbox and does not yet load arbitrary ELF binaries or provide ring-3 process isolation. Those require virtual-memory management, context switching, syscall entry, and an executable loader, which are planned follow-up kernel work.

## Build environment

The Makefile expects an `x86_64-elf` GCC/binutils cross toolchain, GNU Make, `xorriso`, and Git. On Ubuntu/Debian, install `make`, `gcc`, `binutils`, `xorriso`, `git`, and build an x86_64-elf cross compiler (or adjust `CROSS` to your toolchain). Windows users can build inside WSL2 Ubuntu.

```sh
make toolchain-check
make
make run
```

The first `make` clones/builds Limine's host utility if it is not already present. `make iso` creates `build/novaos.iso`; `make run` launches it in QEMU (QEMU must be installed).

## QEMU

```sh
qemu-system-x86_64 -M q35 -m 512M -cdrom build/novaos.iso -serial stdio -no-reboot -no-shutdown
```

The kernel prints diagnostics to the QEMU serial console. A framebuffer splash is initialized when the bootloader supplies a compatible RGB framebuffer.

## Layout

- `kernel/boot/` — Limine requests and boot handoff
- `kernel/arch/x86_64/` — CPU tables, interrupt entry, PIC, PIT
- `kernel/drivers/` — serial and framebuffer
- `kernel/mm/` — physical frame allocator and heap
- `kernel/core/` — kernel entry, logging, panic, utilities
- `kernel/task/` — cooperative task scheduler
- `kernel/apps/` — built-in app registry and sample apps
- `include/` — shared kernel interfaces

## Current limitations

No disk/filesystem driver, keyboard driver, network stack, USB, SMP, preemptive context switching, ring-3 user mode, ELF loader, or desktop shell is included yet. The scheduler uses timer ticks to pace cooperative task callbacks; callbacks must not block or run for long periods. The next milestone can add a real desktop after input, storage, and process foundations are in place.

## License

Kernel code: MIT. The Limine bootloader and protocol retain their own upstream licenses; see `vendor/limine/` when populated.
