# Real-time Operating system [RTOS] Brief

## Introduction

- operating system is a layer between the hardware and the application;
  - direct access to HW
  - manage HW according to predefined rules and policies
  - hide HW complexity from the application perspective
  - enable a lot of features like multitasking
- A real-time operating system is like general-purpose ones but it's specially designed to run applications with _very precise timing and a high degree of reliability_
  it is also called correct function in correct timing
- it responds in timely fashion and that does not mean faster response

### Hard vs Soft real-time

- Hard real-time:
  - a system that should meet the desired deadlines at all times (100 percent)
  - missing a single deadline can have fatal consequences such as safety issues
- Soft real-time:
  - a system that mostly meet the desired deadlines on average
  - soft RTOS can miss a few deadlines without failing the overall system

|                    | Hard real-time                                                       | Soft real-time                                             |
| ------------------ | -------------------------------------------------------------------- | ---------------------------------------------------------- |
| Examples           | airbag controller, pacemaker, anti-lock brakes (ABS), flight control | video streaming, online games, VoIP calls, touch screen UI |
| Missing a deadline | failure, may be dangerous                                            | lower quality (a dropped frame, a small delay)             |

```mermaid
flowchart LR
    E["Event<br/>e.g. crash sensor fires"] --> P["Processing"] --> D{"Done before<br/>the deadline?"}
    D -- "yes" --> OK["Correct function<br/>in correct timing"]
    D -- "no, hard RTOS" --> F["System failure"]
    D -- "no, soft RTOS" --> Q["Degraded quality"]
```

---

## Tasks

- Task, also called a thread, is the basic block for an application written in RTOS
- it is a simple program with an infinite loop
- each task has its own stack, cpu registers, priority

```c
void vTaskBlink(void *pvParameters)
{
    for (;;)                          /* infinite loop: a task never returns */
    {
        toggle_led();                 /* do some work */
        vTaskDelay(pdMS_TO_TICKS(500)); /* block for 500 ms so other tasks can run */
    }
}
```

- Multitasking is the process of switching the cpu between several tasks
- Multitasking maximize the cpu utilization

### Polling vs Interrupts

- with polling, we are checking an event through an infinite loop
  - checks all devices in a round robin fashion
  - main drawback: the application needs to wait and check whether the new information has arrived, it may miss some events
  - example: the loop reads a button then spends 200 ms updating a display, a 50 ms button press during the display update is missed
- with interrupt, an external or internal event interrupts the processor to inform that a device needs its service
  - the processor jumps to the interrupt service routine [ISR]
  - ISR is a function executes once related interrupt happens

```mermaid
flowchart LR
    A["Check device 1"] --> B["Check device 2"] --> C["Check device 3"] --> A
```

### Resource

- A resource is any entity used by the task: I/O device, memory, file
- A shared resource is used between more than one task
  - each task should have exclusive access to the shared resource to prevent data corruption
  - example: two tasks print to the same UART, task 1 sends "Hello" and task 2 sends "World", without protection the output may be mixed like "HWeolrllod"
- **Mutual exclusion**: only one task is allowed inside the critical section (or using the resource) at a time, all the others must wait for their turn
  - achieved by: disabling interrupts, disabling the scheduler, semaphores, mutexes (all covered below)
  - for more: https://www.geeksforgeeks.org/operating-systems/mutual-exclusion-in-synchronization/

### Critical section of code

- a section of code that should NOT be interrupted
- by disabling the interrupt before this action then enable it again after that

---

## RTOS Kernel

- a kernel is the core component of any os
- kernel components:
  1. **scheduler** is a set of algorithms that determines which task executes when
  2. **objects** are special kernel constructs that help _developers_ create applications
  3. **Services** are operations that the kernel performs on an object

```mermaid
flowchart TB
    K["RTOS Kernel"]
    K --> S["Scheduler<br/>decides which task runs"]
    K --> O["Objects<br/>tasks, semaphores, queues, timers"]
    K --> V["Services<br/>operations on the objects"]
```

- example of the difference:
  - object: a semaphore
  - service: `xSemaphoreTake()` and `xSemaphoreGive()`, operations performed on that semaphore
  - scheduler: after a give, it decides which task runs next (the one that was waiting, or the current one)

### priority based kernel

- those are kernels that decide which task will run regarding its priority
- the highest priority task is always ready to run

```mermaid
stateDiagram-v2
    [*] --> Ready: task created
    Ready --> Running: scheduler picks the highest priority ready task
    Running --> Ready: preempted by a higher priority task
    Running --> Blocked: waits for a delay, an event or a semaphore
    Blocked --> Ready: event happens or timeout ends
```

- there are two types of priority based kernels:

| non-preemptive                                                                                        | preemptive                                                                          |
| ----------------------------------------------------------------------------------------------------- | ----------------------------------------------------------------------------------- |
| ISR makes higher priority task ready to run                                                           | ISR makes the higher priority task run immediately                                  |
| the new higher priority task will run when the current task ends                                      | the kernel returns back to the low priority task after finishing the new higher one |
| this minimises the data corruption in multitasking because each task finishes before the other begins | this gives the best response time for the highest priority task                     |

**Non-preemptive**

```mermaid
sequenceDiagram
    participant L as Low task
    participant I as ISR
    participant H as High task
    Note over L: Low task running
    I->>H: ISR makes High task ready
    Note over L: Low keeps running until it ends
    L->>H: Low ends, High starts
    Note over H: High task running
```

**Preemptive**

```mermaid
sequenceDiagram
    participant L as Low task
    participant I as ISR
    participant H as High task
    Note over L: Low task running
    I->>H: ISR makes High task ready
    L->>H: kernel switches to High immediately
    Note over H: High task running
    H->>L: High finishes, back to Low
    Note over L: Low continues
```

---

## RTOS scheduler

- In most RTOS, the developers are responsible for setting the priority of each task, and the scheduler will decide which task will run regarding this priority
- The scheduler is not responsible for bad design in determining the priority of tasks
- bad design may lead that a high priority task hogs the processor for long time, this is called CPU starvation
- scheduler has no control on tasks in the blocked status; if task is blocked then the scheduler waits for event to unblock it
- if no events happened, it would be a bad design from your side because all the tasks become likely to be blocked causing a system failure

### What if two tasks have the same priority are ready?

- some RTOS make it illegal to set two tasks with the same priority, here the number of tasks in an application are limited by the priority levels of the kernel
- others will slice time between the two tasks (Round Robin Fashion), each task runs for a fixed time called **time slice** (also called **quantum**), then the kernel switches to the next one
- some will run one task until it blocks then run the other one

### System tasks

- The tasks the system uses to run its internal operations
- RTOS system tasks should have their **reserved priorities**, that we shouldn't use in our application tasks
- Examples
  - initialization or startup tasks: initializes the system, creates and starts system tasks
  - idle task: set to the lowest priority, executes in an endless loop, ensures that the PC (program counter) is always valid, developer can implement their own idle task e.g power conservation such as system suspension after a period of time
  - logging task: logs system messages
  - exception-handling task
  - debug agent task

### Task object data

- each task has an associated:
  - name
  - unique ID
  - priority
  - task control block (TCB)
  - stack
  - task routine (function body)

```mermaid
flowchart LR
    subgraph TCB["TCB: data about the task, kept in RAM"]
        A["name, ID"]
        B["priority, status"]
        C["stack pointer"]
        D["pointer to routine"]
    end
    C --> STACK["Stack<br/>private memory of the task"]
    D --> ROUTINE["Task routine<br/>the function body, the code"]
```

| TCB                                      | Task routine                        |
| ---------------------------------------- | ----------------------------------- |
| data the kernel keeps **about** the task | the code the task **executes**      |
| one per task, in RAM                     | the function body, usually in flash |
| status, priority, stack pointer...       | the infinite loop                   |

**Hello world in RTOS** (two tasks, FreeRTOS style):

```c
void vTask1(void *pvParameters)
{
    for (;;)
    {
        printf("Hello from Task 1\n");
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}

void vTask2(void *pvParameters)
{
    for (;;)
    {
        printf("Hello from Task 2\n");
        vTaskDelay(pdMS_TO_TICKS(500));
    }
}

int main(void)
{
    /*             routine, name,   stack size (words), parameter, priority, handle */
    xTaskCreate(vTask1, "Task1", 128, NULL, 1, NULL);
    xTaskCreate(vTask2, "Task2", 128, NULL, 1, NULL);

    vTaskStartScheduler();   /* starts multitasking, never returns (it also creates the idle task) */
    for (;;);                /* never reached */
}
```

---

## Task context

- every task has its own context (its own data)
- every task created has its own data structure called task control block (tcb)
- the tcb saves task data like
  - task status
  - id
  - priority
  - stack pointer
  - pointer to function (the task itself)
- some private data is also saved in its own stack and cpu registers

```mermaid
flowchart TB
    subgraph CTX["Task context"]
        TCB["TCB<br/>status, id, priority,<br/>stack pointer, function pointer"]
        STK["Task stack<br/>local variables, return addresses"]
        REG["CPU registers<br/>saved when the task stops running"]
    end
```

### context switching

- it is how to switch the processor between the context of one task to the another, the system must
  - save the state of the old process
  - load the saved state for the new process
  - the new process continues from where it left off just before the context switch
- when the task is not running, its context is frozen within the tcb, to be restored the next time the task runs
- context switching is performed by the **Dispatcher**, a part of the scheduler
- it takes some CPU time (overhead), so switching too often wastes processing time

```mermaid
sequenceDiagram
    participant A as Task A
    participant K as Kernel dispatcher
    participant B as Task B
    A->>K: switch needed, a tick or a higher priority task is ready
    K->>K: save Task A's registers
    K->>K: load Task B's saved registers
    K->>B: Task B continues where it left off
```

---

## Shared data and race conditions

### Shared data problem

- happens when two tasks (or a task and an ISR) use the same data, and one of them is interrupted in the middle of using it
- the other one sees data that is only **half updated**
- example: a timer ISR updates the time every minute, a task reads it

```c
struct { int hours; int minutes; } now;   /* shared, updated by the timer ISR */

/* task */
h = now.hours;      /* reads 12 */
                    /* <-- ISR fires here: time changes from 12:59 to 13:00 */
m = now.minutes;    /* reads 0 */
                    /* the task thinks it is 12:00, an hour that is wrong */
```

- the read is not **atomic** (it cannot finish in one uninterruptible step)
- on an 8-bit CPU even reading a 32-bit variable takes several instructions, so it is not atomic
- solution: protect the access with mutual exclusion

### Race condition

- the result depends on **which task runs first** or **where the task switch happens**
- same program, different results from run to run
- example: two tasks do `counter++`, which is really three steps: load, add, store

| Step | Task A                               | Task B                      | counter |
| ---- | ------------------------------------ | --------------------------- | ------- |
| 1    | loads counter (5)                    |                             | 5       |
| 2    |                                      | preempts, loads counter (5) | 5       |
| 3    |                                      | adds 1, stores 6            | 6       |
| 4    | adds 1 to its old copy (5), stores 6 |                             | 6       |

- expected 7 but got 6, one update is lost
- hard to debug: it happens rarely, and may disappear when you add a print (the timing changes)
- the shared data problem above is also a race condition
- fix: mutual exclusion around the shared access

### Reentrant vs non-reentrant functions

- a **reentrant** function can be interrupted in the middle and safely called again (by another task or an ISR) before the first call finishes
- a function is reentrant if it:
  - uses only local variables and parameters (they live on the caller's own stack, so each call has its own copy)
  - does not use global or static data (or only reads constants)
  - does not call non-reentrant functions
- why it matters in RTOS: each task has its own stack, but the **code and global data are shared**, so many tasks may be inside the same function at the same time

```c
int temp;                        /* global: ONE copy shared by every caller */

void swap(int *a, int *b)        /* NON-reentrant */
{
    temp = *a;                   /* if a task switch happens here and another task calls swap(), */
    *a   = *b;                   /* it overwrites temp, and this call finishes with wrong data   */
    *b   = temp;
}

void swap_r(int *a, int *b)      /* reentrant */
{
    int temp = *a;               /* local: each call gets its own copy on its own stack */
    *a = *b;
    *b = temp;
}
```

- C library examples: `strtok()` and `rand()` keep hidden static data (non-reentrant), their reentrant versions are `strtok_r()` and `rand_r()`

### Gray area of reentrancy

- some functions are not clearly reentrant or not, it depends on how and where they are used
- note: **reentrant** (safe even if interrupted and called again) is not exactly **thread-safe** (safe when several tasks call it, may use locks)

| Case                                                         | Verdict                       | Why                                                                                  |
| ------------------------------------------------------------ | ----------------------------- | ------------------------------------------------------------------------------------ |
| uses only local variables                                    | reentrant                     | each call has its own copy                                                           |
| reads a global that never changes                            | reentrant                     | nobody modifies it                                                                   |
| modifies a global, protected by a mutex                      | thread-safe, but not for ISRs | an ISR cannot wait for a mutex, and calling it again from the same task can deadlock |
| uses only local variables but calls `printf()` or `malloc()` | non-reentrant                 | it inherits the problem of the function it calls                                     |
| reads a 32-bit global                                        | depends on the CPU            | one instruction on a 32-bit CPU (atomic), several on an 8-bit CPU (not atomic)       |
| writes to a peripheral register (UART)                       | depends                       | the hardware keeps its own state, two callers can mix their data                     |

- rule of thumb: if a function touches anything outside its own stack, ask "what if I am interrupted here and it is called again?"

---

## Protecting shared resources

```mermaid
flowchart LR
    ME["Mutual exclusion<br/>one task at a time"] --> A["Disable interrupts"]
    ME --> B["Disable the scheduler"]
    ME --> C["Semaphore"]
    ME --> D["Mutex"]
```

### Disabling and enabling interrupts

- the simplest way: disable interrupts before the critical section, enable them after it
- nothing can interrupt the code, no ISR and no task switch (the tick is also an interrupt)

```c
taskENTER_CRITICAL();    /* interrupts off */
shared_counter++;        /* critical section */
taskEXIT_CRITICAL();     /* interrupts back on */
```

- pros: fast and simple, protects against tasks **and** ISRs
- cons:
  - while disabled, the system cannot respond to anything (interrupt latency grows)
  - must be very short, a few instructions
  - never call blocking functions inside
  - restore the **previous** state instead of always enabling, so nested critical sections work

### Disabling and enabling the scheduler

- stops the kernel from switching tasks, but interrupts stay enabled

```c
vTaskSuspendAll();       /* no task switch from here */
update_shared_table();   /* critical section */
xTaskResumeAll();        /* scheduler runs again */
```

- pros: protects data shared between tasks, and ISRs still respond on time
- cons:
  - does **not** protect against an ISR that uses the same data
  - every other task is frozen, even those that do not use the resource
  - keep it short, never block inside

|                         | Disable interrupts                       | Disable scheduler                                 |
| ----------------------- | ---------------------------------------- | ------------------------------------------------- |
| Stops other tasks       | yes                                      | yes                                               |
| Stops ISRs              | yes                                      | no                                                |
| Effect on response time | worse (ISRs delayed)                     | better (ISRs still run)                           |
| Use for                 | very short code, data shared with an ISR | a bit longer code, data shared only between tasks |

### Semaphores

- a kernel object used to control access to a shared resource, or to signal an event
- it is a **counter** plus a list of tasks waiting on it
- two operations:
  - **Take** (also wait, pend, P): if count > 0, decrement and continue, otherwise the task goes to Blocked
  - **Give** (also post, signal, V): increment the count, and a waiting task (if any) becomes Ready
- the RTOS decides which waiting task gets it first, usually the highest priority one

```mermaid
flowchart TD
    T["Task calls Take"] --> C{"Count > 0 ?"}
    C -- "yes" --> D["Count = Count - 1<br/>task continues"]
    C -- "no" --> W["Task is Blocked<br/>until someone calls Give"]
    G["Task calls Give"] --> I["Count = Count + 1"] --> U["A waiting task, if any,<br/>becomes Ready"]
```

### Semaphore types

- **binary semaphore**: value is only 0 or 1, like a flag
- **counting semaphore**: value from 0 up to N
  - to manage a pool of N identical resources (e.g. 3 buffers), start it at N
  - to count events: an ISR gives it every time an event happens, the task takes once per event, so no event is lost even if the task is slow (a binary one would lose the second event)
  - example: a parking lot with 3 spots, the 4th car waits until one leaves

```c
xBufSem = xSemaphoreCreateCounting(3, 3);   /* max 3, starts with 3 free buffers */
xSemaphoreTake(xBufSem, portMAX_DELAY);     /* get a buffer, blocks if all 3 are taken */
/* ... use the buffer ... */
xSemaphoreGive(xBufSem);                    /* return it */
```

|          | Binary                    | Counting                                  |
| -------- | ------------------------- | ----------------------------------------- |
| Values   | 0 or 1                    | 0 to N                                    |
| Used for | one resource, or a signal | a pool of N resources, or counting events |

### Resource synchronization

- using a semaphore to give tasks **exclusive access** to a shared resource (UART, display, buffer)
- start it at **1** (available): every task does take, use the resource, give
- the task that takes it is the same task that gives it back

```mermaid
sequenceDiagram
    participant T1 as Task 1
    participant S as Semaphore init 1
    participant T2 as Task 2
    T1->>S: Take, count 1 to 0
    Note over T1: uses the resource
    T2->>S: Take
    Note over T2: Blocked, count is 0
    T1->>S: Give
    S->>T2: unblock
    Note over T2: uses the resource
    T2->>S: Give
```

### Semaphore for task synchronization

- using a semaphore as a **signal**: one task (or an ISR) tells another "something happened, go on"
- start it at **0**: the waiting task takes it and blocks, the other side gives it when the event occurs
- the waiting task sleeps (Blocked) instead of polling, so it saves CPU
- example: a UART ISR gives the semaphore when data arrives, a task processes the data

```mermaid
sequenceDiagram
    participant T as Processing task
    participant S as Semaphore init 0
    participant I as UART ISR
    T->>S: Take
    Note over T: Blocked, nothing to process yet
    I->>S: Give, data arrived
    S->>T: unblock
    Note over T: processes the data
```

```c
void vUartISR(void)
{
    BaseType_t woken = pdFALSE;
    xSemaphoreGiveFromISR(xDataReady, &woken);   /* signal: data arrived */
    portYIELD_FROM_ISR(woken);
}

void vProcessTask(void *pvParameters)
{
    for (;;)
    {
        xSemaphoreTake(xDataReady, portMAX_DELAY);   /* sleeps until the signal */
        process_data();
    }
}
```

|                     | Resource synchronization             | Task synchronization                       |
| ------------------- | ------------------------------------ | ------------------------------------------ |
| Purpose             | one task at a time uses the resource | one side tells the other an event happened |
| Initial value       | 1 (available)                        | 0 (nothing happened yet)                   |
| Who takes and gives | the same task takes then gives       | one gives (task or ISR), another takes     |

### Deadlock

- two or more tasks wait for each other **forever**, none of them can continue
- example: Task A holds resource 1 and wants resource 2, Task B holds resource 2 and wants resource 1

```mermaid
sequenceDiagram
    participant A as Task A
    participant B as Task B
    A->>A: takes Resource 1
    B->>B: takes Resource 2
    A->>B: wants Resource 2, blocked
    B->>A: wants Resource 1, blocked
    Note over A,B: both wait forever
```

- it needs all four of these conditions together:
  1. mutual exclusion
  2. hold and wait (holds one resource while waiting for another)
  3. no preemption (a resource cannot be taken away)
  4. circular wait
- prevent it by breaking one of them:
  - always take resources in the **same order**
  - use a **timeout** when taking
  - take one resource at a time, and release quickly

---

## Priority problems

### Priority inversion

- a **high** priority task is stuck waiting for a **low** priority task, and a **medium** priority task runs instead of both
- scenario: Low holds a mutex, High needs it, Medium is unrelated

| Time | Running | What happens                                                               |
| ---- | ------- | -------------------------------------------------------------------------- |
| t1   | Low     | takes the mutex                                                            |
| t2   | High    | becomes ready, preempts Low, tries to take the mutex and is Blocked        |
| t3   | Low     | continues, still holds the mutex                                           |
| t4   | Medium  | becomes ready, preempts Low                                                |
| t5   | Medium  | runs as long as it wants, Low cannot release the mutex, High keeps waiting |
| t6   | Low     | Medium is done, Low releases the mutex                                     |
| t7   | High    | finally runs                                                               |

- High effectively waited for Medium, a lower priority task, for an unknown time
- real example: the Mars Pathfinder (1997) kept resetting because of priority inversion, it was fixed by enabling priority inheritance

### Priority inheritance

- the fix: when a high priority task blocks on a mutex, the kernel **temporarily raises** the owner's priority to the blocked task's priority
- Medium can no longer preempt it, so the owner finishes quickly
- when the owner releases the mutex, its priority goes back to normal
- works with mutexes because they have an **owner** (a semaphore has none)

```mermaid
flowchart TD
    A["Low task holds the mutex"] --> B["High task needs the mutex<br/>and gets Blocked"]
    B --> C["Kernel raises Low to High priority<br/>it inherits it"]
    C --> D["Low finishes its work<br/>Medium cannot preempt it"]
    D --> E["Low gives the mutex<br/>and returns to its own priority"]
    E --> F["High task takes the mutex and runs"]
```

### CPU starvation

- a task is Ready but **never gets the CPU** because higher priority tasks keep running
- usual cause: a high priority task that never blocks, e.g. a loop `while (1) { read_sensor(); }` with no delay or wait
- fix:
  - make high priority tasks **block** (delay, wait for an event or semaphore)
  - design the priorities carefully
- not the same as deadlock: a starved task is Ready and waiting for the CPU, deadlocked tasks are Blocked waiting for each other

---

## Mutex

### Mutex

- short for **mut**ual **ex**clusion, a special binary semaphore made to protect shared resources
- main feature: **ownership**, the task that locks it is the one that must unlock it
- supports **priority inheritance** (in most RTOS)
- cannot be used from an ISR (an ISR cannot block and is not a task)
- some RTOS offer a **recursive mutex**: the same task can take it several times, and must give it the same number of times
- think of it as a key to a room: only the person who locked the door unlocks it

```c
SemaphoreHandle_t xUartMutex;

xUartMutex = xSemaphoreCreateMutex();            /* created already available */

void vTask(void *pvParameters)
{
    for (;;)
    {
        xSemaphoreTake(xUartMutex, portMAX_DELAY);   /* lock */
        uart_send("Hello");                          /* critical section */
        xSemaphoreGive(xUartMutex);                  /* unlock, by the same task */
        vTaskDelay(pdMS_TO_TICKS(100));
    }
}
```

### Mutex vs binary semaphore

|                      | Mutex                                        | Binary semaphore                  |
| -------------------- | -------------------------------------------- | --------------------------------- |
| Main use             | protect a shared resource (mutual exclusion) | signal an event (synchronization) |
| Ownership            | yes, the task that takes it gives it back    | no, any task or ISR can give it   |
| Priority inheritance | yes                                          | no                                |
| Used from an ISR     | no                                           | yes (give from an ISR)            |
| Typical pattern      | the same task takes then gives               | one gives, another takes          |

- rule: **protecting** something, use a mutex. **Signaling** something, use a binary semaphore
- a binary semaphore used for protection has no inheritance (priority inversion is possible) and anyone can give it by mistake

**Which tool for which problem?**

| Problem                                         | Tool                  |
| ----------------------------------------------- | --------------------- |
| a tiny piece of code shared with an ISR         | disable interrupts    |
| short code shared only between tasks            | disable the scheduler |
| protect a resource (UART, buffer) between tasks | mutex                 |
| a task or ISR tells a task "event happened"     | binary semaphore      |
| N identical resources, or counting events       | counting semaphore    |

git restore --staged <file>
