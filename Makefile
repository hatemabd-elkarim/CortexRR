CC      = arm-none-eabi-gcc
APP    ?= app/main.c
CFLAGS  = -mcpu=cortex-m3 -mthumb -O0 -g -Wall -ffreestanding -Iarch -Ibsp -Ikernel -Ilib $(EXTRA_CFLAGS)
LDFLAGS = -T linker/mps2_an385.ld -nostdlib -Wl,-Map=build/kernel.map

# every .c / .S of the OS is picked up automatically; only the application is chosen with APP=
SRCS    = $(wildcard arch/*.c arch/*.S bsp/*.c kernel/*.c lib/*.c) $(APP)
HDRS    = $(wildcard arch/*.h bsp/*.h kernel/*.h lib/*.h)

all: build/kernel.elf

# build/.config changes only when APP or EXTRA_CFLAGS change, so switching them forces a rebuild
build/.config: FORCE
	@mkdir -p build
	@echo "$(APP) $(EXTRA_CFLAGS)" | cmp -s - $@ || echo "$(APP) $(EXTRA_CFLAGS)" > $@

build/kernel.elf: $(SRCS) $(HDRS) linker/mps2_an385.ld build/.config
	@mkdir -p build
	$(CC) $(CFLAGS) $(SRCS) $(LDFLAGS) -o $@

run: all
	qemu-system-arm -M mps2-an385 -cpu cortex-m3 -nographic -kernel build/kernel.elf -serial mon:stdio

debug: all
	qemu-system-arm -M mps2-an385 -cpu cortex-m3 -nographic -kernel build/kernel.elf -serial mon:stdio -S -gdb tcp::1234

test:
	bash tests/run_all.sh

clean:
	rm -rf build

FORCE:

.PHONY: all run debug test clean FORCE