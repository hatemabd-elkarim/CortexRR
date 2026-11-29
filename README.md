# RTOS for ARM Cortex-M3

A small real-time operating system (RTOS) kernel written from scratch in C and ARM assembly. It runs on a **Cortex-M3** chip simulated by **QEMU**.

## What it does

- Runs several **tasks** at the same time on one CPU by switching between them very fast
- **Preemptive round-robin scheduler:** a timer interrupt (SysTick, every 1 ms) gives each task a 10 ms turn
- Task switching in the **PendSV** handler (ARM assembly): saves one task's registers and loads the next task's
- Prints to the terminal through the board's **UART**

## Requirements

- ARM GCC toolchain (`arm-none-eabi-gcc`)
- QEMU with ARM support (`qemu-system-arm`)
- `make`
- Optional: GDB for ARM (`arm-none-eabi-gdb` or `gdb-multiarch`)

## Installation

**Debian / Ubuntu**

```
sudo apt update
sudo apt install -y gcc-arm-none-eabi binutils-arm-none-eabi \
                    qemu-system-arm gdb-multiarch make git
```

**Fedora**

```
sudo dnf install -y arm-none-eabi-gcc-cs arm-none-eabi-newlib qemu-system-arm make git
```

**macOS (Homebrew)**

```
brew install qemu make git arm-none-eabi-gcc arm-none-eabi-gdb
```

**Windows:** use WSL2 with Ubuntu (`wsl --install`), then follow the Debian / Ubuntu steps inside it.

_Package names change between distributions. If one is not found, search for it (for example `apt search arm-none-eabi`)._

**Check the installation**

```
arm-none-eabi-gcc --version
qemu-system-arm -M help | grep mps2-an385
```

The second command must print a line containing `mps2-an385`. If it does not, your QEMU is too old.

## Build and run

From the project root:

```
git clone <repo-url>
cd <repo-folder>
make          # builds build/kernel.elf
make run      # starts the RTOS in QEMU
```

**Expected output:**

```
RTOS start
AAAAAAAAAAAABBBBBBBBBBBBAAAAAAAAAAAABBBBBBBB...
```

Blocks of `A` and `B` taking turns mean the two tasks are being switched by the kernel.

**Quit QEMU:** press **Ctrl-A**, release, then press **X**.

### Other commands

| Command                       | What it does                                        |
| ----------------------------- | --------------------------------------------------- |
| `make APP=app/test_sem.c run` | run a different application instead of `app/main.c` |
| `make debug`                  | start QEMU paused, waiting for GDB on port 1234     |
| `make test`                   | build and run all tests, then print a summary       |
| `make clean`                  | delete the `build/` folder                          |

**Debugging with GDB** (two terminals, both inside the toolchain environment):

```
# terminal 1
make debug

# terminal 2
arm-none-eabi-gdb build/kernel.elf      # or: gdb-multiarch build/kernel.elf
(gdb) target remote :1234
(gdb) break PendSV_Handler
(gdb) continue
```

## Project structure

```
.
├── Makefile
├── linker/            # memory map of the board
├── arch/              # Cortex-M3 specific: startup, context switch, SysTick
├── bsp/               # board specific: UART driver
├── kernel/            # tasks, scheduler, (later) semaphores and mutex
├── lib/               # helpers: linked list, print functions
├── app/               # demo and test applications
├── tests/             # test scripts
└── docs/              # explanations and diagrams
```
