# Yaran OS 4.3 – Full Modular Build System

CC       = gcc
ASM      = nasm
LD       = ld
CFLAGS   = -m32 -ffreestanding -fno-pie -nostdlib -I. -fno-stack-protector
ASMFLAGS = -f elf32
LDFLAGS  = -m elf_i386 -T kernel/link.ld

# All object files (kernel modules + lib + games + apps)
OBJS = kernel/start.o \
       kernel/core/main.o \
       kernel/drivers/vga.o \
       kernel/drivers/keyboard.o \
       kernel/drivers/idt.o \
       kernel/drivers/isr.o \
       kernel/drivers/isr_stubs.o \
       kernel/drivers/pic.o \
       kernel/drivers/pit.o \
       kernel/vfs/vfs.o \
       kernel/shell/shell.o \
       lib/lib.o \
       games/snake.o \
       games/2048.o \
       games/tetris.o \
       games/pacman.o \
	   games/invaders.o \
	   games/breakout.o \
	   games/minesweeper.o \
	   kernel/drivers/power.o \
	   apps/vi.o \
	   apps/bash/bash.o \

# Final ISO image
all: yaran-os.iso

yaran-os.iso: kernel/kernel.elf boot/grub/grub.cfg
	@mkdir -p iso/boot/grub
	cp kernel/kernel.elf iso/boot/kernel.elf
	cp boot/grub/grub.cfg iso/boot/grub/grub.cfg
	grub-mkrescue -o $@ iso

# Link all object files into kernel.elf
kernel/kernel.elf: $(OBJS) kernel/link.ld
	$(LD) $(LDFLAGS) -o $@ $(OBJS)

# Assembly files
kernel/start.o: kernel/start.asm
	$(ASM) $(ASMFLAGS) $< -o $@

kernel/drivers/isr_stubs.o: kernel/drivers/isr_stubs.asm
	$(ASM) $(ASMFLAGS) $< -o $@

# C source files (generic rule for all subdirectories)
%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

games/%.o: games/%.c
	$(CC) $(CFLAGS) -c $< -o $@

kernel/drivers/%.o: kernel/drivers/%.c
	$(CC) $(CFLAGS) -c $< -o $@

apps/%.o: apps/%.c
	$(CC) $(CFLAGS) -c $< -o $@

# Run in QEMU
run: yaran-os.iso
	qemu-system-x86_64 -cdrom yaran-os.iso

# Clean everything
clean:
	rm -rf iso *.iso kernel/**/*.o lib/*.o games/*.o kernel/kernel.elf

.PHONY: all clean run
