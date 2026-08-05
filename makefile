all: yaran-os.iso

yaran-os.iso: kernel/kernel.elf boot/grub/grub.cfg
	mkdir -p iso/boot/grub
	cp kernel/kernel.elf iso/boot/kernel.elf
	cp boot/grub/grub.cfg iso/boot/grub/grub.cfg
	grub-mkrescue -o $@ iso

kernel/kernel.elf: kernel/start.o kernel/kernel.o kernel/link.ld
	ld -m elf_i386 -T kernel/link.ld -o $@ kernel/start.o kernel/kernel.o

kernel/start.o: kernel/start.asm
	nasm -f elf32 $< -o $@

kernel/kernel.o: kernel/kernel.c
	gcc -m32 -ffreestanding -fno-pie -nostdlib -c $< -o $@

run: yaran-os.iso
	qemu-system-x86_64 -cdrom yaran-os.iso

clean:
	rm -rf iso *.iso kernel/*.o kernel/kernel.elf

.PHONY: all clean run
