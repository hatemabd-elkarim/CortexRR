# Project Plan: Our Small RTOS

This file explains:

- Where are we starting from
- What is still missing, and what to do first

---

## 1. What we have built so far

We have a **kernel** that runs on a simulated ARM chip (Cortex-M3 inside QEMU). It can run **two tasks at the same time**, by switching between them very fast.

**In one sentence:** every 10 milliseconds the kernel says "time is up!" and gives the CPU to the next task, in a circle (A, B, A, B, ...). This is called **round-robin**.

```mermaid
flowchart LR
    A["Power on"] --> B["Boot code<br/>sets up memory"]
    B --> C["main() creates<br/>task A and task B"]
    C --> D["os_start() runs task A"]
    D --> E["Timer ticks<br/>every 1 ms"]
    E --> F{"10 ms passed?"}
    F -- "no" --> E
    F -- "yes" --> G["Switch to the next task"]
    G --> E
```

### The files we have, and what each one does

| File                    | What it does (simple words)                                                                                        |
| ----------------------- | ------------------------------------------------------------------------------------------------------------------ |
| `linker/mps2_an385.ld`  | A map that tells the compiler where code and variables go in memory                                                |
| `arch/startup.c`        | The very first code that runs when the chip starts. Sets up memory, then calls `main()`                            |
| `bsp/uart.c`            | Lets us print text to the terminal                                                                                 |
| `arch/port.c`           | Starts the timer (SysTick), and builds a "fake history" for each new task so it can start (see _fake stack_ below) |
| `arch/context_switch.S` | The part that actually **switches** from one task to another (saves one task's data, loads the other's)            |
| `kernel/task.c`         | Keeps the list of tasks, picks the next one, and counts timer ticks                                                |
| `kernel/rtos.h`         | The list of functions that applications may use (`task_create`, `os_start`, ...)                                   |
| `app/main.c`            | A demo: two tasks, one prints `A`, the other prints `B`                                                            |
| `Makefile`              | `make` builds the project, `make run` runs it in QEMU                                                              |
| `README.md`             | Explains the ARM hardware (SysTick, PendSV, etc.)                                                                  |

**Proof that it works:** when we run it, we see `RTOS start` followed by blocks of `A`s and `B`s taking turns.

### What our kernel can NOT do yet

- A task cannot **sleep** (wait for some time)
- A task cannot **wait** for something (like another task finishing a job)
- The kernel treats every task as "always ready to run"
- There is nothing to run if all tasks are waiting (no **idle task**)
- Nothing protects the kernel's own data from being changed in the middle of an update
- No semaphores and no mutexes (the main goal of the project)

---

## 2. The next steps (in order)

Each step needs the one before it.

```mermaid
flowchart TB
    S1["Step 1<br/>Critical sections"] --> S2["Step 2<br/>Task states"]
    S2 --> S3["Step 3<br/>Idle task + skip tasks that cannot run"]
    S3 --> S4["Step 4<br/>task_delay (sleep)"]
    S4 --> S5["Step 5<br/>Block / unblock"]
    S5 --> S6["Step 6<br/>Semaphores"]
    S6 --> S7["Step 7<br/>Mutex"]
    S7 --> S8["Step 8<br/>Race demo, tests, report"]
```

### Step 1: Critical sections

- **Simple words:** a _critical section_ is a short moment where we turn off interrupts so nothing can interrupt us while we change the kernel's data. Think of closing the door while you change something on a whiteboard, so nobody reads it half-changed.
- **What to write:** two functions in `arch/port.c`: `port_enter_critical()` and `port_exit_critical()`.
- **Important detail:** `enter` must **remember** whether interrupts were already off, and `exit` must put things back exactly as they were. Otherwise one critical section inside another turns interrupts on too early.
- **How to check:** the A/B demo still works the same.

### Step 2: Task states

- **Simple words:** right now the kernel's notebook page for each task (the **TCB**) only stores where the task's data is saved. We add "what is this task doing right now?":
  - **READY**: waiting in line for its turn
  - **RUNNING**: using the CPU right now
  - **SLEEPING**: waiting for some time to pass
  - **BLOCKED**: waiting for something to happen (used later by semaphores)
- **What to write:** in `kernel/task.c`, add `state`, `wake_tick` (when to wake up), and a list node to the TCB. For now, set every task to READY.
- **How to check:** the A/B demo still works the same.

### Step 3: Idle task, and skip tasks that cannot run

- **Simple words:** once tasks can sleep, there may be a moment when **nobody** wants the CPU. The CPU still needs something to run, so we add an **idle task**: a task that does nothing and never stops. The scheduler must also **skip** tasks that are not READY.
- **What to write:**
  - An idle task that loops forever (it can run the `wfi` instruction, which means "sleep until the next interrupt"). Keep it **outside** the normal list and use it only when no other task is READY.
  - Change `scheduler_next()` to look for the next READY task instead of just "the next one".
- **How to check:** temporarily mark task B as SLEEPING: only `A` prints. Mark both as SLEEPING: nothing prints, but it must **not crash or freeze**.

### Step 4: `task_delay(ticks)`

- **Simple words:** lets a task say "wake me up in 100 ms". The kernel marks it SLEEPING and switches to another task. Every timer tick, the kernel checks the sleepers and wakes the ones whose time has come.
- **What to write:**
  - `task_delay()`: set `wake_tick = now + ticks`, state = SLEEPING, ask for a switch.
  - In `SysTick_Handler`: wake every sleeping task whose time is up (state back to READY).
- **Careful:** compare times like this: `(int32_t)(now - wake_tick) >= 0`. It keeps working even when the tick counter wraps around after about 49 days.
- **How to check:** three tasks that print `F`, `M`, `S` with delays 100, 200, 500. In 1 second you should see about 10 `F`, 5 `M`, and 2 `S`.

### Step 5: Block and unblock (the building block)

- **Simple words:** two small functions that semaphores and mutexes will both use:
  - `task_block(list)`: put the current task into a waiting line, mark it BLOCKED, switch away
  - `task_unblock(list)`: take the first task out of the waiting line, mark it READY
- Needs the **linked list** from Wave 1.
- **How to check:** one task blocks itself, another task unblocks it a second later.

### Step 6: Semaphores

- **Simple words:** a semaphore is a **counter of tickets**. `sem_wait` takes a ticket; if there are none, the task sleeps until someone gives one. `sem_post` gives a ticket and wakes one waiting task.
- **Important detail:** "check the counter" and "go to sleep" must happen **inside one critical section**. Otherwise a ticket can arrive in between and the task sleeps forever.
- **How to check:** the producer/consumer test (`app/test_sem.c`) prints `PASS`.

### Step 7: Mutex

- **Simple words:** a mutex is a **key to a room**. Only one task can be inside. The task that locked it is the **owner**, and only the owner can unlock. Almost the same code as a semaphore, plus an `owner` field.
- **How to check:** the race demo (`app/test_race.c`).

### Step 8: Race demo, tests, report

- **Race demo:** two tasks add 1 to the same number 10,000 times each. Without a mutex the answer is **wrong** (less than 20,000). With a mutex it is **exactly 20,000**. This is the key result for the report.
- Then: protect the UART with a mutex, run all the tests, and write the report.

---

## Words explained

| Word                         | Simple meaning                                                                                                                                 |
| ---------------------------- | ---------------------------------------------------------------------------------------------------------------------------------------------- |
| **Kernel**                   | The core part of an operating system: it decides which task runs                                                                               |
| **Task**                     | A function that runs "at the same time" as other tasks, like a separate little program                                                         |
| **Interrupt**                | Like a phone ringing: the CPU pauses what it is doing, answers, then goes back to it                                                           |
| **Timer tick (SysTick)**     | A timer that rings the "interrupt phone" every 1 ms. The kernel uses it as its clock                                                           |
| **Context switch**           | Saving one task's data and loading another's, so the CPU can switch tasks. The task never notices                                              |
| **Stack**                    | A task's private notepad in memory. It stores the task's local variables and where it was                                                      |
| **Fake stack**               | A new task has never run, so we write a pretend "it was interrupted here" note on its notepad. When the kernel "returns" to it, it just starts |
| **TCB (task control block)** | The kernel's notebook page about one task: where its stack is, what state it is in, when it should wake up                                     |
| **Scheduler**                | The rule that picks the next task to run                                                                                                       |
| **Round-robin**              | Everyone gets a turn in a circle, each for the same time slice                                                                                 |
| **Time slice**               | How long a task may run before it must give the CPU up (10 ms for us)                                                                          |
| **Critical section**         | A short moment where interrupts are off, so we can safely change shared data                                                                   |
| **Race condition**           | A bug where the result depends on who gets there first                                                                                         |
| **Semaphore**                | A counter of tickets. Wait takes one (sleeps if none). Post gives one                                                                          |
| **Mutex**                    | A key to a room. One task at a time, and only the owner may give it back                                                                       |
| **Linked list**              | A chain of boxes where each box knows the next one. We use it for waiting lines                                                                |
| **FIFO**                     | First in, first out, like a normal queue at a shop                                                                                             |
| **Idle task**                | A task that does nothing, so the CPU always has something to run                                                                               |
| **QEMU**                     | A program that pretends to be our chip, so we do not need a real board                                                                         |
| **UART**                     | The serial port we use to print text                                                                                                           |
| **Makefile**                 | The recipe book that tells the computer how to build the project                                                                               |
| **PASS / FAIL**              | The words our tests print so a script can check the result automatically                                                                       |
