# Cortex-M3 Basics for Our RTOS

> A short, simplified guide to the hardware our RTOS runs on: the ARM Cortex-M3 and its built-in ("core") peripherals.

---

## 1. What is ARM Cortex-M?

**Cortex-M** is a family of small, cheap, low-power CPU cores designed by ARM. Chip makers (ST, NXP, Nordic, ...) put one on a chip together with memory and peripherals to make a **microcontroller (MCU)**. These are the chips inside drones, smartwatches, washing machines, and car sensors.

|                      | PC / phone CPU          | Cortex-M microcontroller                            |
| -------------------- | ----------------------- | --------------------------------------------------- |
| Operating system     | Linux, Windows, Android | None (_bare metal_) or a small RTOS like ours       |
| Memory               | Gigabytes of RAM + disk | Kilobytes to megabytes of Flash + SRAM, on the chip |
| Virtual memory (MMU) | Yes                     | No (optional MPU for protection only)               |
| Starting up          | BIOS + bootloader       | CPU reads a table at address 0                      |
| Speed                | GHz                     | MHz                                                 |

**The family:** M0/M0+ (tiny), **M3 (ours)**, M4 (adds DSP and optional FPU), M7 (fast), M33 (adds security features). They all share the same core peripherals, so what you learn on the M3 carries over.

We run a Cortex-M3 inside **QEMU** (`mps2-an385` machine), so no physical board is needed.

---

## 2. The big picture

```mermaid
flowchart TB
    subgraph SoC["Microcontroller chip (our QEMU board)"]
        subgraph CORE["Cortex-M3 processor"]
            CPU["CPU core<br/>registers + ALU"]
            subgraph CP["Core peripherals (built into every Cortex-M)"]
                NVIC["NVIC<br/>interrupt controller"]
                SYST["SysTick<br/>system timer"]
                SCB["SCB<br/>system control + PendSV"]
            end
        end
        MEM["Memory<br/>Flash/Code + SRAM"]
        PER["Board peripherals<br/>UART, GPIO, timers, ..."]
    end
    CPU <--> MEM
    CPU <--> PER
    PER -- "interrupt request" --> NVIC
    NVIC -- "interrupts the CPU" --> CPU
    SYST -- "tick interrupt" --> CPU
    SCB -- "PendSV request" --> CPU
```

Two kinds of peripherals:

- **Core peripherals** (NVIC, SysTick, SCB) are part of the Cortex-M design itself. They are identical on every chip, which makes an RTOS portable.
- **Board peripherals** (UART, GPIO, ...) are added by the chip maker and differ between boards. In our project that is the **UART** used for printing.

---

## 3. CPU registers

Registers are the CPU's tiny, super-fast variables. There are only 16 main ones:

| Register | Name   | Purpose                                                         |
| -------- | ------ | --------------------------------------------------------------- |
| R0 - R3  |        | Function arguments and scratch values                           |
| R4 - R11 |        | Local variables a function must preserve                        |
| R12      | IP     | Scratch register                                                |
| R13      | **SP** | Stack pointer (two copies: **MSP** and **PSP**, see section 7)  |
| R14      | **LR** | Link register: return address (or a special code in interrupts) |
| R15      | **PC** | Program counter: address of the next instruction                |
|          | xPSR   | Flags (zero, carry, ...), Thumb bit, current exception number   |

A few special registers: **PRIMASK** (turns interrupts on/off), **BASEPRI** (masks interrupts below a priority), **CONTROL** (selects which stack and privilege level are used).

> **Key idea:** a task's _context_ is just these registers plus its stack.
> A **context switch** = save the old task's registers, load the new task's registers.

---

## 4. Memory map

The Cortex-M has no separate "I/O instructions". Everything, including memory and peripherals, lives at fixed addresses. Writing to the right address controls hardware (_memory-mapped I/O_).

| Address range | What is there                           | In our project                           |
| ------------- | --------------------------------------- | ---------------------------------------- |
| `0x00000000`  | Code (Flash/ROM): vector table, program | `.text`, `.rodata`, initial `.data` copy |
| `0x20000000`  | SRAM: variables and stacks              | `.data`, `.bss`, task stacks             |
| `0x40000000`  | Board peripherals                       | UART0 at `0x40004000`                    |
| `0xE0000000`  | Core peripherals (SysTick, NVIC, SCB)   | `0xE000E010`, `0xE000ED04`, ...          |

This is exactly what `linker/mps2_an385.ld` describes.

---

## 5. Core peripherals

### 5.1 NVIC: the interrupt controller

Think of it as a **receptionist for interrupts**. Devices (UART, timers, buttons) raise interrupt requests, and the NVIC decides which one the CPU handles first, based on **priority**. If a more urgent one arrives, it can interrupt a less urgent handler.

> **Priority rule:** a **lower number = more urgent**.

Our kernel only uses the core exceptions (SysTick and PendSV), and the UART is polled, so we don't need external interrupts yet.

### 5.2 SysTick: the system heartbeat

An **alarm clock built into the CPU**. It's a 24-bit counter that counts down; when it hits 0 it fires an interrupt and starts over.

```mermaid
flowchart LR
    L["Load LOAD value"] --> C["Count down every CPU clock"]
    C --> Z{"Reached 0?"}
    Z -- "no" --> C
    Z -- "yes" --> I["Fire SysTick interrupt"]
    I --> L
```

Our setup: CPU clock 25 MHz, `LOAD = 25,000,000 / 1000 - 1`, so SysTick fires **every 1 ms**. That is our RTOS _tick_.

| Register    | Address      | Role                                                  |
| ----------- | ------------ | ----------------------------------------------------- |
| `SYST_CTRL` | `0xE000E010` | bit 0 enable, bit 1 interrupt on, bit 2 use CPU clock |
| `SYST_LOAD` | `0xE000E014` | value to count down from                              |
| `SYST_VAL`  | `0xE000E018` | current value (write clears it)                       |

What our `SysTick_Handler` does: increase the tick count and, every 10 ticks, ask for a context switch.

### 5.3 PendSV: the "switch tasks later" interrupt

PendSV is an interrupt that **software triggers on purpose**, by setting a bit (`PENDSVSET`, bit 28 of `SCB_ICSR` at `0xE000ED04`). It is given the **lowest priority**, so it only runs once all other interrupts are done.

Why not switch tasks directly inside SysTick? Because SysTick may have interrupted _another_ interrupt handler. Switching tasks there would break that handler. So SysTick only says "a switch is needed", and PendSV safely does it when nothing else is running.

### 5.4 SCB: system control block

A bundle of control registers at `0xE000ED00`. We use:

| Register | Address      | Why we use it                                      |
| -------- | ------------ | -------------------------------------------------- |
| `ICSR`   | `0xE000ED04` | Set PendSV pending (request a context switch)      |
| `VTOR`   | `0xE000ED08` | Address of the vector table (read in `port_start`) |
| `SHPR3`  | `0xE000ED20` | Priorities of PendSV and SysTick                   |

Our priorities: **SysTick = 0x80, PendSV = 0xFF** (lowest, so it always runs last).

---

## 6. Interrupts and the vector table

At address `0x00000000` sits the **vector table**: a list of addresses, one per exception, telling the CPU which function to run.

| Entry | Meaning                                             | Our handler                                               |
| ----- | --------------------------------------------------- | --------------------------------------------------------- |
| 0     | Initial stack pointer (top of RAM)                  | `_estack`                                                 |
| 1     | Reset                                               | `Reset_Handler`                                           |
| 2     | NMI                                                 | default (loops forever)                                   |
| 3     | HardFault (CPU error: bad address, bad instruction) | default (loops forever, so a crash _looks like a freeze_) |
| 11    | SVCall                                              | default                                                   |
| 14    | **PendSV**                                          | `PendSV_Handler` (assembly)                               |
| 15    | **SysTick**                                         | `SysTick_Handler` (C)                                     |
| 16+   | External interrupts through the NVIC                | not used yet                                              |

**What the hardware does automatically** when an interrupt happens:

```mermaid
sequenceDiagram
    participant T as Running task
    participant HW as CPU hardware
    participant H as Handler
    T->>HW: interrupt arrives
    HW->>HW: push 8 registers on the stack
    HW->>HW: look up handler in vector table
    HW->>H: jump to handler
    H-->>HW: return using EXC_RETURN value in LR
    HW->>HW: pop the 8 registers
    HW->>T: task resumes exactly where it was
```

The 8 registers the hardware pushes are: **R0, R1, R2, R3, R12, LR, PC, xPSR**. That is why our PendSV only has to save **R4-R11** by hand.

When a handler starts, **LR holds a special value** (`EXC_RETURN`, e.g. `0xFFFFFFFD` = "return to thread mode using PSP"). Returning with `bx lr` makes the hardware restore the registers and resume the task.

---

## 7. Two stacks and two modes

```mermaid
flowchart LR
    subgraph Thread["Thread mode: our tasks"]
        PSP["Uses PSP<br/>each task has its own stack"]
    end
    subgraph Handler["Handler mode: interrupts and kernel"]
        MSP["Uses MSP<br/>one shared kernel stack"]
    end
    Thread -- "interrupt / exception" --> Handler
    Handler -- "exception return" --> Thread
```

- **MSP** (main stack pointer): used at boot and by all interrupt handlers.
- **PSP** (process stack pointer): used by tasks. Changing PSP is how we switch tasks.
- Setting bit 1 of `CONTROL` makes thread mode use PSP (done in `port_start`).

---

## 8. The context switch, step by step

```mermaid
sequenceDiagram
    participant A as Task A
    participant ST as SysTick_Handler
    participant PS as PendSV_Handler
    participant B as Task B
    A->>ST: SysTick fires (every 1 ms)
    ST->>ST: tick_count++
    ST->>PS: every 10 ms, set PendSV pending
    Note over PS: waits until no other handler is running (lowest priority)
    PS->>PS: save R4-R11 of A on A's stack
    PS->>PS: store A's stack pointer in its TCB
    PS->>PS: scheduler_next() picks B
    PS->>PS: load B's stack pointer, restore R4-R11
    PS-->>B: exception return, B continues
```

**A brand-new task has never run, so we fake its stack** (`port_init_stack`). It must look like the task was interrupted, so the first "return from interrupt" starts it. Layout from **low to high address**:

| Slot         | Saved by          | Initial value                                |
| ------------ | ----------------- | -------------------------------------------- |
| R4 - R11     | software (PendSV) | 0                                            |
| R0 - R3, R12 | hardware          | 0                                            |
| LR           | hardware          | `task_return_trap` (tasks must never return) |
| PC           | hardware          | the task's function                          |
| xPSR         | hardware          | `0x01000000` (Thumb bit set)                 |

---

## 9. Boot sequence

```mermaid
flowchart LR
    A["Power on / reset"] --> B["CPU reads word 0 at address 0<br/>sets MSP"]
    B --> C["CPU reads word 1<br/>jumps to Reset_Handler"]
    C --> D["Reset_Handler copies .data<br/>and zeroes .bss"]
    D --> E["main()"]
    E --> F["os_start()"]
    F --> G["port_start launches the first task"]
```

No bootloader, no OS: the vector table is all the CPU needs to start.

---

## 10. Where this lives in our code

```mermaid
flowchart TB
    APP["app/main.c<br/>demo tasks"] --> K["kernel/task.c<br/>tasks, scheduler, tick"]
    K --> ARCH["arch/port.c + context_switch.S<br/>stack setup, PendSV, SysTick config"]
    K --> BSP["bsp/uart.c<br/>serial output"]
    ARCH --> HW["Cortex-M3 hardware<br/>SysTick, PendSV, registers"]
    BSP --> HW
```

| Concept                                  | File                    |
| ---------------------------------------- | ----------------------- |
| Memory map                               | `linker/mps2_an385.ld`  |
| Vector table, boot                       | `arch/startup.c`        |
| SysTick and priority setup, fake stacks  | `arch/port.c`           |
| PendSV context switch, first-task launch | `arch/context_switch.S` |
| TCB, round-robin scheduler, tick handler | `kernel/task.c`         |
| UART driver (memory-mapped I/O)          | `bsp/uart.c`            |

---

## 11. Gotchas

- **Thumb bit:** Cortex-M runs only Thumb code, so jump targets must have bit 0 set. Jumping to an address with bit 0 clear raises a HardFault. (We hit this in `port_start`.)
- **Stack alignment:** stacks must be 8-byte aligned.
- **PendSV must be the lowest priority**, or a switch could happen in the middle of another handler.
- **Tasks must never return.** There is nothing to return to.
- **Keep critical sections short.** Disabling interrupts delays the tick.
- **QEMU is forgiving and not cycle-accurate.** Don't judge timing on it, and write code as if it runs on a real chip.

---

## 12. Mini glossary

| Term          | Meaning                                                                    |
| ------------- | -------------------------------------------------------------------------- |
| MCU           | Microcontroller: CPU + memory + peripherals on one chip                    |
| Bare metal    | Running code with no OS                                                    |
| ISR / handler | Function that runs when an interrupt happens                               |
| Context       | A task's CPU registers + stack                                             |
| TCB           | Task control block: the kernel's record of a task                          |
| Tick          | Regular timer interrupt (every 1 ms here) that drives the scheduler        |
| MMIO          | Memory-mapped I/O: controlling hardware by reading/writing fixed addresses |

**Further reading:** _The Definitive Guide to ARM Cortex-M3 and Cortex-M4 Processors_ (Joseph Yiu), and the ARMv7-M Architecture Reference Manual.
