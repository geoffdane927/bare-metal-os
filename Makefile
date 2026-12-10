CROSS ?= x86_64-elf-
CC := $(CROSS)gcc
LD := $(CROSS)ld
CFLAGS := -std=gnu11 -O2 -Wall -Wextra -Werror -ffreestanding -fno-stack-protector -fno-pic -fno-pie -m64 -march=x86-64 -mtune=generic -mno-red-zone -mgeneral-regs-only -mcmodel=kernel -Iinclude
ASFLAGS := -m64 -march=x86-64 -mtune=generic -ffreestanding -fno-pic -fno-pie -mno-red-zone
LDFLAGS := -nostdlib -z max-page-size=0x1000 -T linker.ld
SOURCES := $(shell find kernel -name '*.c')
ASM_SOURCES := $(shell find kernel -name '*.S')
USER_OBJECTS := build/user_demo_blob.o build/user_fault_demo_blob.o
OBJECTS := $(patsubst kernel/%.c,build/%.o,$(SOURCES)) $(patsubst kernel/%.S,build/%.asm.o,$(ASM_SOURCES)) $(USER_OBJECTS)
LEGACY_CFLAGS := -m32 -march=i686 -mtune=generic -std=gnu11 -O2 -Wall -Wextra -Werror -ffreestanding -fno-stack-protector -fno-pic -fno-pie -fno-builtin -fno-unwind-tables -fno-asynchronous-unwind-tables
LEGACY_OBJECTS := build/legacy/boot.o build/legacy/main.o build/legacy/console.o build/legacy/pci.o build/legacy/keyboard.o build/legacy/shell.o
.PHONY: all clean iso run toolchain-check limine legacy-iso legacy-run
all: iso
toolchain-check:
	@command -v $(CC) >/dev/null || (echo "Missing $(CC). Set CROSS= to your cross compiler prefix."; exit 1)
	@command -v xorriso >/dev/null || (echo "Missing xorriso."; exit 1)
	@command -v qemu-system-x86_64 >/dev/null || echo "Note: QEMU is optional; install qemu-system-x86 to run."
build/%.o: kernel/%.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@
build/%.asm.o: kernel/%.S
	@mkdir -p $(dir $@)
	$(CC) $(ASFLAGS) -c $< -o $@
build/user_demo.o: user/demo.S
	@mkdir -p $(dir $@)
	$(CC) $(ASFLAGS) -c $< -o $@
build/user_demo.elf: build/user_demo.o user/linker.ld
	$(LD) -nostdlib -z max-page-size=0x1000 -T user/linker.ld -o $@ $<
build/user_demo_blob.o: build/user_demo.elf
	cd build && $(LD) -r -b binary user_demo.elf -o user_demo_blob.o
build/user_fault_demo.o: user/fault_demo.S
	@mkdir -p $(dir $@)
	$(CC) $(ASFLAGS) -c $< -o $@
build/user_fault_demo.elf: build/user_fault_demo.o user/linker.ld
	$(LD) -nostdlib -z max-page-size=0x1000 -T user/linker.ld -o $@ $<
build/user_fault_demo_blob.o: build/user_fault_demo.elf
	cd build && $(LD) -r -b binary user_fault_demo.elf -o user_fault_demo_blob.o
build/kernel.elf: $(OBJECTS) linker.ld
	$(LD) $(LDFLAGS) -o $@ $(OBJECTS)
limine:
	@test -d vendor/limine || (mkdir -p vendor && git clone https://github.com/limine-bootloader/limine.git --branch=v8.x-binary --depth=1 vendor/limine)
	$(MAKE) -C vendor/limine
iso: build/kernel.elf limine
	rm -rf build/iso_root && mkdir -p build/iso_root/boot/limine
	cp build/kernel.elf build/iso_root/boot/kernel.elf
	cp limine.conf build/iso_root/limine.conf
	cp vendor/limine/limine-bios.sys vendor/limine/limine-bios-cd.bin vendor/limine/limine-uefi-cd.bin build/iso_root/boot/limine/
	mkdir -p build/iso_root/EFI/BOOT
	cp vendor/limine/BOOTX64.EFI build/iso_root/EFI/BOOT/BOOTX64.EFI
	xorriso -as mkisofs -R -r -J -b boot/limine/limine-bios-cd.bin -no-emul-boot -boot-load-size 4 -boot-info-table --efi-boot boot/limine/limine-uefi-cd.bin -efi-boot-part --efi-boot-image --protective-msdos-label build/iso_root -o build/novaos.iso
	vendor/limine/limine bios-install build/novaos.iso
run: iso
	@test -f build/novaos-disk.img || truncate -s 16M build/novaos-disk.img
	qemu-system-x86_64 -M pc -m 512M -boot order=d -cdrom build/novaos.iso -drive file=build/novaos-disk.img,format=raw,if=ide,index=0 -serial stdio -no-reboot -no-shutdown

# Independent 32-bit live boot path for Pentium III-class and newer IA-32 CPUs.
build/legacy/%.o: legacy/%.c
	@mkdir -p $(dir $@)
	gcc $(LEGACY_CFLAGS) -c $< -o $@
build/legacy/boot.o: legacy/boot.S
	@mkdir -p $(dir $@)
	gcc -m32 -march=i686 -ffreestanding -fno-pic -fno-pie -c $< -o $@
build/novaos-legacy.elf: $(LEGACY_OBJECTS) legacy/linker.ld
	ld -m elf_i386 -nostdlib -T legacy/linker.ld -o $@ $(LEGACY_OBJECTS)
	@grub-file --is-x86-multiboot2 $@
legacy-iso: build/novaos-legacy.elf
	@command -v grub-mkrescue >/dev/null || (echo "Install grub-pc-bin grub-common xorriso mtools."; exit 1)
	rm -rf build/legacy_iso && mkdir -p build/legacy_iso/boot/grub
	cp build/novaos-legacy.elf build/legacy_iso/boot/novaos-legacy.elf
	cp legacy/grub.cfg build/legacy_iso/boot/grub/grub.cfg
	grub-mkrescue -o build/novaos-legacy.iso build/legacy_iso
legacy-run: legacy-iso
	qemu-system-i386 -M pc -m 128M -cdrom build/novaos-legacy.iso -serial stdio -no-reboot
clean:
	rm -rf build
