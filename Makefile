# Compiler & linker
ASM           = nasm
LIN           = ld
CC            = gcc

# Directory
SOURCE_FOLDER = src
OUTPUT_FOLDER = bin
ISO_NAME      = ROSE

# discover sources and create corresponding object paths in $(OUTPUT_FOLDER)
SRCS := $(shell find $(SOURCE_FOLDER) -name '*.c')
ASRCS := $(shell find $(SOURCE_FOLDER) -name '*.s' ! -name 'kernel-entrypoint.s')
OBJS := $(patsubst $(SOURCE_FOLDER)/%.c,$(OUTPUT_FOLDER)/%.o,$(SRCS))
AOBJS := $(patsubst $(SOURCE_FOLDER)/%.s,$(OUTPUT_FOLDER)/%.o,$(ASRCS))

# Flags
WARNING_CFLAG = -Wall -Wextra -Werror
DEBUG_CFLAG   = -fshort-wchar -g
STRIP_CFLAG   = -nostdlib -fno-stack-protector -nostartfiles -nodefaultlibs -ffreestanding
CFLAGS        = $(DEBUG_CFLAG) $(WARNING_CFLAG) $(STRIP_CFLAG) -m32 -c -I$(SOURCE_FOLDER)
AFLAGS        = -f elf32 -g -F dwarf
LFLAGS        = -T $(SOURCE_FOLDER)/linker.ld -melf_i386


run: all
	@qemu-system-i386 -s -S -cdrom $(OUTPUT_FOLDER)/$(ISO_NAME).iso
all: build
build: iso
clean:
	rm -rf *.o *.iso $(OUTPUT_FOLDER)/kernel $(OUTPUT_FOLDER)/*.o




# build kernel from all discovered object files
kernel: $(OUTPUT_FOLDER)/kernel-entrypoint.o $(OBJS) $(AOBJS)
	@$(LIN) $(LFLAGS) $(OUTPUT_FOLDER)/kernel-entrypoint.o $(OBJS) $(AOBJS) -o $(OUTPUT_FOLDER)/kernel
	@echo Linking object files and generate elf32...
	@rm -f *.o $(OUTPUT_FOLDER)/*.o

# assemble kernel entrypoint
$(OUTPUT_FOLDER)/kernel-entrypoint.o: $(SOURCE_FOLDER)/kernel-entrypoint.s
	@mkdir -p $(dir $@)
	$(ASM) $(AFLAGS) $< -o $@

# generic rule: compile src/dir/foo.c -> bin/dir/foo.o
$(OUTPUT_FOLDER)/%.o: $(SOURCE_FOLDER)/%.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) $< -o $@

# generic rule: assemble src/dir/foo.s -> bin/dir/foo.o (excluding kernel-entrypoint.s)
$(OUTPUT_FOLDER)/%.o: $(SOURCE_FOLDER)/%.s
	@mkdir -p $(dir $@)
	$(ASM) $(AFLAGS) $< -o $@

iso: kernel
	@mkdir -p $(OUTPUT_FOLDER)/iso/boot/grub
	@cp $(OUTPUT_FOLDER)/kernel     $(OUTPUT_FOLDER)/iso/boot/
	@cp other/grub1                 $(OUTPUT_FOLDER)/iso/boot/grub/
	@cp $(SOURCE_FOLDER)/menu.lst   $(OUTPUT_FOLDER)/iso/boot/grub/
	@genisoimage -R                   \
        -b boot/grub/grub1         \
        -no-emul-boot              \
        -boot-load-size 4          \
        -A os                      \
        -input-charset utf8        \
        -quiet                     \
        -boot-info-table           \
        -o $(OUTPUT_FOLDER)/$(ISO_NAME).iso \
        $(OUTPUT_FOLDER)/iso
	@rm -r $(OUTPUT_FOLDER)/iso/
