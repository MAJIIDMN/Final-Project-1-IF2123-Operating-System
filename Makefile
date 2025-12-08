# Compiler & linker
ASM           = nasm
LIN           = ld
CC            = gcc

# Directory
SOURCE_FOLDER = src
OUTPUT_FOLDER = bin
ISO_NAME      = ROSE

# Flags
WARNING_CFLAG = -Wall -Wextra -Werror
DEBUG_CFLAG   = -fshort-wchar -g
STRIP_CFLAG   = -nostdlib -fno-stack-protector -nostartfiles -nodefaultlibs -ffreestanding
CFLAGS        = $(DEBUG_CFLAG) $(WARNING_CFLAG) $(STRIP_CFLAG) -m32 -c -I$(SOURCE_FOLDER)
AFLAGS        = -f elf32 -g -F dwarf
LFLAGS        = -T $(SOURCE_FOLDER)/linker.ld -melf_i386

# Disk
DISK_NAME      = storage


run: all
	@qemu-system-i386 -s -S -drive file=$(OUTPUT_FOLDER)/$(DISK_NAME).bin,format=raw,if=ide,index=0,media=disk -cdrom $(OUTPUT_FOLDER)/$(ISO_NAME).iso
all: build
build: iso
clean:
	rm -rf *.o *.iso $(OUTPUT_FOLDER)/kernel $(OUTPUT_FOLDER)/$(DISK_NAME).bin



kernel:
	@$(ASM) $(AFLAGS) $(SOURCE_FOLDER)/kernel-entrypoint.s -o $(OUTPUT_FOLDER)/kernel-entrypoint.o
	@$(ASM) $(AFLAGS) $(SOURCE_FOLDER)/cpu/intsetup.s -o $(OUTPUT_FOLDER)/intsetup.o
	@$(ASM) $(AFLAGS) $(SOURCE_FOLDER)/context-switch.s -o $(OUTPUT_FOLDER)/context-switch.o
# TODO: Compile C file with CFLAGS
	$(CC) $(CFLAGS) $(SOURCE_FOLDER)/kernel.c -o $(OUTPUT_FOLDER)/kernel.o
	$(CC) $(CFLAGS) $(SOURCE_FOLDER)/stdlib/string.c -o $(OUTPUT_FOLDER)/string.o
	$(CC) $(CFLAGS) $(SOURCE_FOLDER)/cpu/gdt.c -o $(OUTPUT_FOLDER)/gdt.o
	$(CC) $(CFLAGS) $(SOURCE_FOLDER)/cpu/portio.c -o $(OUTPUT_FOLDER)/portio.o
	$(CC) $(CFLAGS) $(SOURCE_FOLDER)/text/framebuffer.c -o $(OUTPUT_FOLDER)/framebuffer.o
	$(CC) $(CFLAGS) $(SOURCE_FOLDER)/text/welcome.c -o $(OUTPUT_FOLDER)/welcome.o
	$(CC) $(CFLAGS) $(SOURCE_FOLDER)/text/shelltext.c -o $(OUTPUT_FOLDER)/shelltext.o
	$(CC) $(CFLAGS) $(SOURCE_FOLDER)/cpu/interrupt.c -o $(OUTPUT_FOLDER)/interrupt.o
	$(CC) $(CFLAGS) $(SOURCE_FOLDER)/cpu/idt.c -o $(OUTPUT_FOLDER)/idt.o
	$(CC) $(CFLAGS) $(SOURCE_FOLDER)/driver/keyboard.c -o $(OUTPUT_FOLDER)/keyboard.o
	$(CC) $(CFLAGS) $(SOURCE_FOLDER)/driver/disk.c -o $(OUTPUT_FOLDER)/disk.o
	$(CC) $(CFLAGS) $(SOURCE_FOLDER)/filesystem/ext2.c -o $(OUTPUT_FOLDER)/ext2.o
	$(CC) $(CFLAGS) $(SOURCE_FOLDER)/memory/paging.c -o $(OUTPUT_FOLDER)/paging.o
	$(CC) $(CFLAGS) $(SOURCE_FOLDER)/shell/cat.c -o $(OUTPUT_FOLDER)/cat.o
	$(CC) $(CFLAGS) $(SOURCE_FOLDER)/shell/grep.c -o $(OUTPUT_FOLDER)/grep.o
	$(CC) $(CFLAGS) $(SOURCE_FOLDER)/shell/touch.c -o $(OUTPUT_FOLDER)/touch.o
	$(CC) $(CFLAGS) $(SOURCE_FOLDER)/shell/ls.c -o $(OUTPUT_FOLDER)/ls.o
	$(CC) $(CFLAGS) $(SOURCE_FOLDER)/shell/cd.c -o $(OUTPUT_FOLDER)/cd.o
	$(CC) $(CFLAGS) $(SOURCE_FOLDER)/shell/mkdir.c -o $(OUTPUT_FOLDER)/mkdir.o
	$(CC) $(CFLAGS) $(SOURCE_FOLDER)/shell/rm.c -o $(OUTPUT_FOLDER)/rm.o
	$(CC) $(CFLAGS) $(SOURCE_FOLDER)/shell/cp.c -o $(OUTPUT_FOLDER)/cp.o
	$(CC) $(CFLAGS) $(SOURCE_FOLDER)/shell/mv.c -o $(OUTPUT_FOLDER)/mv.o
	$(CC) $(CFLAGS) $(SOURCE_FOLDER)/shell/exec.c -o $(OUTPUT_FOLDER)/exec.o
	$(CC) $(CFLAGS) $(SOURCE_FOLDER)/shell/kill.c -o $(OUTPUT_FOLDER)/kill.o
	$(CC) $(CFLAGS) $(SOURCE_FOLDER)/shell/badapple.c -o $(OUTPUT_FOLDER)/badapple.o
	$(CC) $(CFLAGS) $(SOURCE_FOLDER)/shell/ps.c -o $(OUTPUT_FOLDER)/ps.o
	$(CC) $(CFLAGS) $(SOURCE_FOLDER)/shell/find.c -o $(OUTPUT_FOLDER)/find.o
	$(CC) $(CFLAGS) $(SOURCE_FOLDER)/shell/shell-utils.c -o $(OUTPUT_FOLDER)/shell-utils.o
	$(CC) $(CFLAGS) $(SOURCE_FOLDER)/process.c -o $(OUTPUT_FOLDER)/process.o
	$(CC) $(CFLAGS) $(SOURCE_FOLDER)/scheduler.c -o $(OUTPUT_FOLDER)/scheduler.o
	$(CC) $(CFLAGS) $(SOURCE_FOLDER)/driver/cmos.c -o $(OUTPUT_FOLDER)/cmos.o
# End of TODO
	@$(LIN) $(LFLAGS) bin/*.o -o $(OUTPUT_FOLDER)/kernel
	@echo Linking object files and generate elf32...
	@rm -f *.o

iso: kernel
	@mkdir -p $(OUTPUT_FOLDER)/iso/boot/grub
	@cp $(OUTPUT_FOLDER)/kernel     $(OUTPUT_FOLDER)/iso/boot/
	@cp other/grub1                 $(OUTPUT_FOLDER)/iso/boot/grub/
	@cp $(SOURCE_FOLDER)/menu.lst   $(OUTPUT_FOLDER)/iso/boot/grub/
# TODO: Create ISO image
	@(cd $(OUTPUT_FOLDER) && \
	genisoimage -R \
		-b boot/grub/grub1 \
		-no-emul-boot \
		-boot-load-size 4 \
		-A os \
		-input-charset utf8 \
		-quiet \
		-boot-info-table \
		-o $(ISO_NAME).iso \
		iso)
# End of TODO
	@rm -r $(OUTPUT_FOLDER)/iso/

disk:
	@qemu-img create -f raw $(OUTPUT_FOLDER)/$(DISK_NAME).bin 4M

inserter:
	@$(CC) -Wno-builtin-declaration-mismatch -g -I$(SOURCE_FOLDER) \
		$(SOURCE_FOLDER)/stdlib/string.c \
		$(SOURCE_FOLDER)/filesystem/ext2.c \
		$(SOURCE_FOLDER)/external/external-inserter.c \
		-o $(OUTPUT_FOLDER)/inserter

user-shell:
	@$(ASM) $(AFLAGS) $(SOURCE_FOLDER)/crt0.s -o crt0.o
	@$(CC)  $(CFLAGS) -fno-pie $(SOURCE_FOLDER)/user-shell.c -o user-shell.o
	@$(CC)  $(CFLAGS) -fno-pie $(SOURCE_FOLDER)/stdlib/string.c -o string.o
	@$(CC)  $(CFLAGS) -fno-pie $(SOURCE_FOLDER)/shell/cat.c -o cat.o
	@$(CC)  $(CFLAGS) -fno-pie $(SOURCE_FOLDER)/shell/grep.c -o grep.o
	@$(CC)  $(CFLAGS) -fno-pie $(SOURCE_FOLDER)/shell/touch.c -o touch.o
	@$(CC)  $(CFLAGS) -fno-pie $(SOURCE_FOLDER)/shell/ls.c -o ls.o
	@$(CC)  $(CFLAGS) -fno-pie $(SOURCE_FOLDER)/shell/cd.c -o cd.o
	@$(CC)  $(CFLAGS) -fno-pie $(SOURCE_FOLDER)/shell/mkdir.c -o mkdir.o
	@$(CC)  $(CFLAGS) -fno-pie $(SOURCE_FOLDER)/shell/rm.c -o rm.o
	@$(CC)  $(CFLAGS) -fno-pie $(SOURCE_FOLDER)/shell/cp.c -o cp.o
	@$(CC)  $(CFLAGS) -fno-pie $(SOURCE_FOLDER)/shell/mv.c -o mv.o
	@$(CC)  $(CFLAGS) -fno-pie $(SOURCE_FOLDER)/shell/exec.c -o exec.o
	@$(CC)  $(CFLAGS) -fno-pie $(SOURCE_FOLDER)/shell/kill.c -o kill.o
	@$(CC)  $(CFLAGS) -fno-pie $(SOURCE_FOLDER)/shell/ps.c -o ps.o
	@$(CC)  $(CFLAGS) -fno-pie $(SOURCE_FOLDER)/shell/find.c -o find.o
	@$(CC)  $(CFLAGS) -fno-pie $(SOURCE_FOLDER)/shell/badapple.c -o badapple.o
	@$(CC)  $(CFLAGS) -fno-pie $(SOURCE_FOLDER)/shell/shell-utils.c -o shell-utils.o
	@$(LIN) -T $(SOURCE_FOLDER)/user-linker.ld -melf_i386 --oformat=binary \
		crt0.o user-shell.o string.o cat.o grep.o touch.o ls.o cd.o mkdir.o rm.o cp.o mv.o exec.o kill.o ps.o shell-utils.o find.o badapple.o -o $(OUTPUT_FOLDER)/shell
	@echo Linking object shell object files and generate flat binary...
	@$(LIN) -T $(SOURCE_FOLDER)/user-linker.ld -melf_i386 --oformat=elf32-i386 \
		crt0.o user-shell.o string.o cat.o grep.o touch.o ls.o cd.o mkdir.o rm.o cp.o mv.o exec.o kill.o ps.o shell-utils.o find.o badapple.o -o $(OUTPUT_FOLDER)/shell_elf
	@echo Linking object shell object files and generate ELF32 for debugging...
	@size --target=binary $(OUTPUT_FOLDER)/shell
	@rm -f *.o	

insert-shell: inserter user-shell
	@echo Inserting shell into root directory... 
	@cd $(OUTPUT_FOLDER); ./inserter shell 2 $(DISK_NAME).bin

clock: 
	@$(ASM) $(AFLAGS) $(SOURCE_FOLDER)/crt0.s -o crt0.o
	@$(CC) $(CFLAGS) -fno-pie -c $(SOURCE_FOLDER)/driver/cmos.c -o cmos.o
	@$(CC) $(CFLAGS) -fno-pie -c $(SOURCE_FOLDER)/clock/clock.c -o clock.o
	@$(CC)  $(CFLAGS) -fno-pie $(SOURCE_FOLDER)/stdlib/string.c -o string.o
	@$(LIN) -T $(SOURCE_FOLDER)/user-linker.ld -melf_i386 --oformat=binary \
		crt0.o clock.o cmos.o string.o -o $(OUTPUT_FOLDER)/clock
	@echo Linking object shell object files and generating flat binary...
	@$(LIN) -T $(SOURCE_FOLDER)/user-linker.ld -melf_i386 --oformat=elf32-i386 \
		crt0.o clock.o cmos.o string.o -o $(OUTPUT_FOLDER)/clock_elf
	@echo Linking object clock object files and generate ELF32 for debugging...
	@size --target=binary $(OUTPUT_FOLDER)/clock
	@rm -f *.o

insert-clock: inserter clock
	@echo Inserting clock into root directory... 
	@cd $(OUTPUT_FOLDER); ./inserter clock 2 $(DISK_NAME).bin

insert-badapple: inserter
	@echo Inserting badapple into root directory... 
	@cd $(OUTPUT_FOLDER); ./inserter badapple 2 $(DISK_NAME).bin
