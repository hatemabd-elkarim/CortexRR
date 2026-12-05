CC      = arm-none-eabi-gcc
CFLAGS  = -mcpu=cortex-m3 -mthumb -O0 -g -Wall -ffreestanding -Iarch -Ibsp -Ikernel -Ilib
LDFLAGS = -T linker/mps2_an385.ld -nostdlib -Wl,-Map=build/kernel.map
APP     ?= app/main.c
SRCS    = arch/startup.c arch/port.c arch/context_switch.S kernel/task.c bsp/uart.c $(APP)

all: build/kernel.elf

build/kernel.elf: $(SRCS) linker/mps2_an385.ld
	@mkdir -p build
	$(CC) $(CFLAGS) $(SRCS) $(LDFLAGS) -o $@

run: all
	qemu-system-arm -M mps2-an385 -cpu cortex-m3 -nographic -kernel build/kernel.elf -serial mon:stdio

debug: all
	qemu-system-arm -M mps2-an385 -cpu cortex-m3 -nographic -kernel build/kernel.elf -serial mon:stdio -S -gdb tcp::1234

clean:
	rm -rf build

.PHONY: all run debug clean
