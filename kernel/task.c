#include "task.h"
#include "port.h"
#include "rtos.h"

#define MAX_TASKS 8
#define TIME_SLICE 10 /* ticks (ms) per task before round-robin switch */
#define IDLE_STACK_WORDS 128

static uint32_t idle_stack[IDLE_STACK_WORDS] __attribute__((aligned(8)));
static tcb_t idle_tcb;

static tcb_t tcbs[MAX_TASKS];
static int task_count;
static int cur_idx;

tcb_t *volatile current_tcb; /* read/written by context_switch.S */
static volatile uint32_t tick_count;

/* Runs only when no other task is READY. It must never sleep or block. */
static void idle_task(void) {
  for (;;) {
  }
}

tcb_t *task_current(void) { return current_tcb; }

void os_init(void) {
  task_count = 0;
  cur_idx = 0;
  tick_count = 0;

  idle_tcb.sp = port_init_stack(idle_stack + IDLE_STACK_WORDS, idle_task);
  idle_tcb.state = TASK_READY;
}

int task_create(void (*fn)(void), uint32_t *stack, uint32_t words) {
  if (task_count >= MAX_TASKS)
    return -1;
  tcbs[task_count].sp = port_init_stack(stack + words, fn);
  tcbs[task_count].state = TASK_READY;

  return task_count++;
}

/* Next READY task after the current one (round-robin), else the idle task. */
static tcb_t *pick_next(void) {
  int i;
  int idx;

  if (task_count == 0)
    return &idle_tcb;

  /* Check tasks after the current task */
  for (i = 1; i < task_count; i++) {
    idx = (cur_idx + i) % task_count;

    if (tcbs[idx].state == TASK_READY) {
      cur_idx = idx;
      return &tcbs[idx];
    }
  }

  /* Check the current task last */
  if (tcbs[cur_idx].state == TASK_READY)
    return &tcbs[cur_idx];

  /* No ready task found */
  return &idle_tcb;
}

/* Called from PendSV (assembly). Selects the next READY task. */
void scheduler_next(void) {
  /* Make the previous task READY if it was RUNNING */
  if (current_tcb->state == TASK_RUNNING)
    current_tcb->state = TASK_READY;

  /* Select the next ready task */
  current_tcb = pick_next();

  /* Mark the selected task as RUNNING */
  current_tcb->state = TASK_RUNNING;
}

void os_start(void) {
  __asm volatile("cpsid i");

  cur_idx = (task_count > 0) ? (task_count - 1) : 0;
  current_tcb = pick_next();
  current_tcb->state = TASK_RUNNING;

  port_init_hw();
  port_start();

  for (;;)
    ;
}

void os_yield(void) { port_yield(); }

/* Step 4: sleep for `ticks` ticks (1 tick = 1 ms).
 * Never call it from the idle task or from an interrupt handler. */
void task_delay(uint32_t ticks) {
  if (ticks == 0 || current_tcb == &idle_tcb)
    return;

  uint32_t s =
      port_enter_critical(); /* SysTick must not run while we edit our TCB */
  current_tcb->wake_tick = tick_count + ticks;
  current_tcb->state = TASK_SLEEPING;
  port_yield(); /* PendSV stays pending until interrupts come back on */
  port_exit_critical(s); /* ... and the switch happens right here */
}

uint32_t os_tick_count(void) { return tick_count; }

void SysTick_Handler(void) {
  int woke = 0;

  tick_count++;

  /* Wake every sleeping task whose time has come. The signed difference
   * keeps working when tick_count wraps around (after about 49 days). */
  for (int i = 0; i < task_count; i++) {
    if (tcbs[i].state == TASK_SLEEPING &&
        (int32_t)(tick_count - tcbs[i].wake_tick) >= 0) {
      tcbs[i].state = TASK_READY;
      woke = 1;
    }
  }

  /* Switch at the end of a time slice, or at once if the CPU was idle and
   * a task just woke up (do not make it wait for the next slice). */
  if ((woke && current_tcb == &idle_tcb) || (tick_count % TIME_SLICE) == 0)
    port_yield(); /* ask for a switch; PendSV does it */
}

/* Block the currently running task.
   Caller must have interrupts disabled. */
void task_block_current_locked(void) {
  if (current_tcb == NULL || current_tcb == &idle_tcb)
    return;

  current_tcb->state = TASK_BLOCKED;

  /* Request a context switch */
  port_yield();
}

/* Public function: block the current task */
void task_block_current(void) {
  uint32_t key = port_enter_critical();

  task_block_current_locked();

  port_exit_critical(key);
}

/* Unblock a specific task.
   Caller must have interrupts disabled. */
int task_unblock_locked(tcb_t *task) {
  if (task == NULL)
    return 0;

  if (task->state != TASK_BLOCKED)
    return 0;

  task->state = TASK_READY;
  return 1;
}

/* Public function: unblock a task */
void task_unblock(tcb_t *task) {
  uint32_t key = port_enter_critical();

  int changed = task_unblock_locked(task);

  /* If CPU is idle, switch immediately */
  int should_yield = changed && (current_tcb == &idle_tcb);

  port_exit_critical(key);

  if (should_yield)
    port_yield();
}

/* caller holds the critical section */
void task_block_on_locked(list_t *line) {
  list_push_back(line, &current_tcb->node);
  task_block_current_locked();
}

tcb_t *task_wake_first_locked(list_t *line) {
  node_t *n = list_pop_front(line);
  if (n == NULL)
    return NULL;
  tcb_t *t = TCB_FROM_NODE(n);
  task_unblock_locked(t);
  return t;
}

/* helpers for sem.c and mutex.c */
void task_block_on_locked(
    list_t *line); /* current task joins the line and blocks */
tcb_t *task_wake_first_locked(
    list_t *line); /* first waiter -> READY, returns it or NULL */