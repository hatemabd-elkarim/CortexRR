#include "rtos.h"
#include "port.h"
#include "task.h"

#define MAX_TASKS   8
#define TIME_SLICE  10   /* ticks (ms) per task before round-robin switch */
#define IDLE_STACK_WORDS 128

static uint32_t idle_stack[IDLE_STACK_WORDS] __attribute__((aligned(8)));
static tcb_t idle_tcb;

static tcb_t tcbs[MAX_TASKS];
static int   task_count;
static int   cur_idx;

tcb_t * volatile current_tcb;      /* read/written by context_switch.S */
static volatile uint32_t tick_count;

static void idle_task(void)
{
    for (;;) { }
}

tcb_t *task_current(void)
{
    return current_tcb;
}

void os_init(void)
{
    task_count = 0;
    cur_idx = 0;
    tick_count = 0;
    
    idle_tcb.sp = port_init_stack(idle_stack + IDLE_STACK_WORDS, idle_task);
    idle_tcb.state = TASK_READY;
}

int task_create(void (*fn)(void), uint32_t *stack, uint32_t words)
{
    if (task_count >= MAX_TASKS) return -1;
    tcbs[task_count].sp = port_init_stack(stack + words, fn);
    tcbs[task_count].state = TASK_READY;

    return task_count++;
}
static tcb_t *pick_next(void)
{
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
void scheduler_next(void)
{
    /* Make the previous task READY if it was RUNNING */
    if (current_tcb->state == TASK_RUNNING)
        current_tcb->state = TASK_READY;

    /* Select the next ready task */
    current_tcb = pick_next();

    /* Mark the selected task as RUNNING */
    current_tcb->state = TASK_RUNNING;
}

void os_start(void)
{
    __asm volatile ("cpsid i");

    cur_idx = (task_count > 0) ? (task_count - 1) : 0;
    current_tcb = pick_next();
    current_tcb->state = TASK_RUNNING;

    port_init_hw();
    port_start();

    for (;;) ;
}

void os_yield(void) { port_yield(); }

uint32_t os_tick_count(void) { return tick_count; }

void SysTick_Handler(void)
{
    tick_count++;
    if ((tick_count % TIME_SLICE) == 0)
        port_yield();               /* ask for a switch; PendSV does it */
}
