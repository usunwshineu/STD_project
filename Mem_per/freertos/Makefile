# Builds the FreeRTOS program -> app.img
#
#   make          build
#   make clean    delete everything that was built
#
# To build AND flash, use the icestorm folder: make flash_freertos
# Needs the FreeRTOS kernel next to this folder:
#   cd .. && git clone https://github.com/FreeRTOS/FreeRTOS-Kernel

CC      = riscv64-unknown-elf-gcc
OBJCOPY = riscv64-unknown-elf-objcopy
SIZE    = riscv64-unknown-elf-size

KERNEL  = ../FreeRTOS-Kernel
PORT    = $(KERNEL)/portable/GCC/RISC-V
C       = ../c

# rv32i_zicsr: the VexRiscv CPU (base integer instructions + CSR access)
CFLAGS = -Wall -Os -march=rv32i_zicsr -mabi=ilp32 \
         -ffreestanding -nostartfiles -nostdlib \
         -ffunction-sections -fdata-sections \
         -I. -I$(C) -I$(KERNEL)/include -I$(PORT) \
         -I$(PORT)/chip_specific_extensions/RV32I_CLINT_no_extensions \
         -I/usr/lib/picolibc/riscv64-unknown-elf/include

# Our files
SOURCES = start.S main.c mini_libc.c ld2450.c \
          $(C)/acia.c $(C)/printf.c

# The FreeRTOS kernel
SOURCES += $(KERNEL)/tasks.c $(KERNEL)/list.c $(KERNEL)/queue.c \
           $(KERNEL)/portable/MemMang/heap_4.c \
           $(PORT)/port.c $(PORT)/portASM.S

all: app.img

# 0. write start.S and lnk-app.lds from the settings in gen_startup.py
start.S lnk-app.lds: gen_startup.py
	python3 gen_startup.py

# 1. compile + link everything into app.elf (lnk-app.lds says where it goes in memory)
app.elf: $(SOURCES) *.h lnk-app.lds
	$(CC) $(CFLAGS) -Wl,--gc-sections,--no-warn-rwx-segments,-T,lnk-app.lds -o app.elf $(SOURCES) -lgcc
	$(SIZE) app.elf

# 2. keep only the bytes that go into memory
app.bin: app.elf
	$(OBJCOPY) -O binary -j .text -j .data app.elf app.bin

# 3. add size + checksum so the boot loader can check the copy
app.img: app.bin
	python3 mkimage.py app.bin app.img

clean:
	rm -f app.elf app.bin app.img

.PHONY: all clean
