all: yaran-os.iso

yaran-os.iso: kernel/kernel.elf boot/grub/grub.cfg
	mkdir -p iso/boot/grub
	cp kernel/kernel.elf iso/boot/kernel.elf
	cp boot/grub/grub.cfg iso/boot/grub/grub.cfg
	grub-mkrescue -o $@ iso

kernel/kernel.elf: kernel/kernel.c kernel/link.ld
	gcc -m32 -ffreestanding -fno-pie -nostdlib -c kernel/kernel.c -o kernel/kernel.o
	ld -m elf_i386 -T kernel/link.ld -o $@ kernel/kernel.o

run: yaran-os.iso
	qemu-system-x86_64 -cdrom yaran-os.iso

clean:
	rm -rf iso *.iso kernel/*.o kernel/kernel.elf

.PHONY: all clean run
