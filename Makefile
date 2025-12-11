# Compiler & linker
ASM           = nasm
LIN           = ld
CC            = gcc

# Directory
SOURCE_FOLDER = src
OUTPUT_FOLDER = bin
ISO_NAME      = OS2025
DISK_NAME     = storage
CMD_SRCS     := $(wildcard $(SOURCE_FOLDER)/usermode/cmd/*.c)
CMD_OBJS     := $(patsubst $(SOURCE_FOLDER)/usermode/cmd/%.c,cmd-%.o,$(CMD_SRCS))

# Flags
WARNING_CFLAG = -Wall -Wextra -Werror
DEBUG_CFLAG   = -fshort-wchar -g
STRIP_CFLAG   = -nostdlib -fno-stack-protector -nostartfiles -nodefaultlibs -ffreestanding
CFLAGS        = $(DEBUG_CFLAG) $(WARNING_CFLAG) $(STRIP_CFLAG) -m32 -c -I$(SOURCE_FOLDER)
AFLAGS        = -f elf32 -g -F dwarf
LFLAGS        = -T $(SOURCE_FOLDER)/linker.ld -melf_i386

.PHONY: all build run clean disk iso kernel inserter user-shell insert-shell time setup dev

all: iso

dev: setup run

setup: clean disk insert-shell

run: iso
	# By default we don't enable QEMU's gdb server (which binds TCP port 1234).
	# To enable GDB server set QEMU_GDB_FLAGS, e.g.:
	#   make run QEMU_GDB_FLAGS="-s -S"
	@qemu-system-i386 $(QEMU_GDB_FLAGS) -drive file=$(OUTPUT_FOLDER)/$(DISK_NAME).bin,format=raw,if=ide,index=0,media=disk -cdrom $(OUTPUT_FOLDER)/$(ISO_NAME).iso

build: iso

$(OUTPUT_FOLDER):
	@mkdir -p $(OUTPUT_FOLDER)

disk: | $(OUTPUT_FOLDER)
	@[ -f $(OUTPUT_FOLDER)/$(DISK_NAME).bin ] || qemu-img create -f raw $(OUTPUT_FOLDER)/$(DISK_NAME).bin 4M

kernel: | $(OUTPUT_FOLDER)
	@$(ASM) $(AFLAGS) $(SOURCE_FOLDER)/kernel-entrypoint.s -o $(OUTPUT_FOLDER)/kernel-entrypoint.o
	@$(ASM) $(AFLAGS) $(SOURCE_FOLDER)/intsetup.s -o $(OUTPUT_FOLDER)/intsetup.o
	@$(ASM) $(AFLAGS) $(SOURCE_FOLDER)/context-switch.s -o $(OUTPUT_FOLDER)/context-switch.o
	@for file in $$(find $(SOURCE_FOLDER) -name "*.c" -not -path "$(SOURCE_FOLDER)/external/*" -not -path "$(SOURCE_FOLDER)/usermode/*"); do $(CC) $(CFLAGS) $$file -o $(OUTPUT_FOLDER)/$$(basename $$file .c).o; done
	@$(LIN) $(LFLAGS) $(OUTPUT_FOLDER)/*.o -o $(OUTPUT_FOLDER)/kernel
	@echo Linking object files and generate elf32...
	@rm -f *.o

$(OUTPUT_FOLDER)/$(ISO_NAME).iso: kernel
	@mkdir -p $(OUTPUT_FOLDER)/iso/boot/grub
	@cp $(OUTPUT_FOLDER)/kernel     $(OUTPUT_FOLDER)/iso/boot/
	@cp other/grub1                 $(OUTPUT_FOLDER)/iso/boot/grub/
	@cp $(SOURCE_FOLDER)/menu.lst   $(OUTPUT_FOLDER)/iso/boot/grub/
	@cd $(OUTPUT_FOLDER) && genisoimage -R -b boot/grub/grub1 -no-emul-boot -boot-load-size 4 -A os -input-charset utf8 -quiet -boot-info-table -o $(ISO_NAME).iso iso
	@rm -r $(OUTPUT_FOLDER)/iso/

iso: $(OUTPUT_FOLDER)/$(ISO_NAME).iso

inserter: | $(OUTPUT_FOLDER)
	# Build the inserter as a host tool for the host architecture (x86_64),
	# and add the multiarch include dir so glibc "bits/..." headers are found.
	@$(CC) -m64 -Wno-builtin-declaration-mismatch -g \
		-I$(SOURCE_FOLDER) -I/usr/include/x86_64-linux-gnu \
		$(SOURCE_FOLDER)/stdlib/string.c \
		$(SOURCE_FOLDER)/ext2.c \
		$(SOURCE_FOLDER)/external/external-inserter.c \
		-o $(OUTPUT_FOLDER)/inserter

user-shell: | $(OUTPUT_FOLDER)
	@$(ASM) $(AFLAGS) $(SOURCE_FOLDER)/usermode/crt0.s -o crt0.o
	@$(CC)  $(CFLAGS) -fno-pie $(SOURCE_FOLDER)/usermode/user-shell.c -o user-shell.o
	@for file in $(CMD_SRCS); do \
		name=$$(basename $$file .c); \
		obj=cmd-$$name.o; \
		$(CC)  $(CFLAGS) -fno-pie $$file -o $$obj; \
	done
	@$(CC)  $(CFLAGS) -fno-pie $(SOURCE_FOLDER)/stdlib/string.c -o string.o
	@$(CC)  $(CFLAGS) -fno-pie -DUSERMODE_STDLIB $(SOURCE_FOLDER)/stdlib/stdlib.c -o stdlib.o
	@$(CC)  $(CFLAGS) -fno-pie $(SOURCE_FOLDER)/usermode/stdio.c -o stdio.o
	@$(CC)  $(CFLAGS) -fno-pie $(SOURCE_FOLDER)/usermode/syscall.c -o syscall.o
	@$(LIN) -T $(SOURCE_FOLDER)/usermode/user-linker.ld -melf_i386 --oformat=binary \
		crt0.o user-shell.o $(CMD_OBJS) string.o stdlib.o stdio.o syscall.o -o $(OUTPUT_FOLDER)/shell
	@echo Linking object shell object files and generate flat binary...
	@$(LIN) -T $(SOURCE_FOLDER)/usermode/user-linker.ld -melf_i386 --oformat=elf32-i386 \
		crt0.o user-shell.o $(CMD_OBJS) string.o stdlib.o stdio.o syscall.o -o $(OUTPUT_FOLDER)/shell_elf
	@echo Linking object shell object files and generate ELF32 for debugging...
	@size --target=binary $(OUTPUT_FOLDER)/shell
	@rm -f *.o

time:
	@$(ASM) $(AFLAGS) $(SOURCE_FOLDER)/usermode/crt0.s -o crt0.o
	@$(CC)  $(CFLAGS) -fno-pie $(SOURCE_FOLDER)/usermode/time.c -o time.o
	@$(CC)  $(CFLAGS) -fno-pie $(SOURCE_FOLDER)/stdlib/string.c -o string.o
	@$(CC)  $(CFLAGS) -fno-pie -DUSERMODE_STDLIB $(SOURCE_FOLDER)/stdlib/stdlib.c -o stdlib.o
	@$(CC)  $(CFLAGS) -fno-pie $(SOURCE_FOLDER)/usermode/stdio.c -o stdio.o
	@$(CC)  $(CFLAGS) -fno-pie $(SOURCE_FOLDER)/usermode/syscall.c -o syscall.o
	@$(LIN) -T $(SOURCE_FOLDER)/usermode/time-linker.ld -melf_i386 --oformat=binary \
		crt0.o time.o string.o stdlib.o stdio.o syscall.o -o $(OUTPUT_FOLDER)/time
	@echo Linking object time object files and generate flat binary...
	@$(LIN) -T $(SOURCE_FOLDER)/usermode/time-linker.ld -melf_i386 --oformat=elf32-i386 \
		crt0.o time.o string.o stdlib.o stdio.o syscall.o -o $(OUTPUT_FOLDER)/time_elf
	@echo Linking object time object files and generate ELF32 for debugging...
	@size --target=binary $(OUTPUT_FOLDER)/time
	@rm -f *.o

insert-shell: disk inserter user-shell time
	@echo "Inserting shell into root directory (inode 1)..."
	@cd $(OUTPUT_FOLDER); ./inserter shell 1 $(DISK_NAME).bin
	@echo "Inserting time into root directory (inode 1)..."
	@cd $(OUTPUT_FOLDER); ./inserter time 1 $(DISK_NAME).bin

clean:
	rm -rf *.o *.iso \
		$(OUTPUT_FOLDER)/kernel \
		$(OUTPUT_FOLDER)/*.o \
		$(OUTPUT_FOLDER)/shell \
		$(OUTPUT_FOLDER)/shell_elf \
		$(OUTPUT_FOLDER)/inserter \
		$(OUTPUT_FOLDER)/$(ISO_NAME).iso \
		$(OUTPUT_FOLDER)/iso \
		$(OUTPUT_FOLDER)/$(DISK_NAME).bin
