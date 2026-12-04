#include "rtos.h"
#include "port.h"
#include "task.h"

#define MAX_TASKS   8
#define TIME_SLICE  10   /* ticks (ms) per task before round-robin switch */

static tcb_t tcbs[MAX_TASKS];
static int   task_count;
static int   cur_idx;

tcb_t * volatile current_tcb;      /* read/written by context_switch.S */
static volatile uint32_t tick_count;

tcb_t *task_current(void)
{
    return current_tcb;
}

void os_init(void)
{
    task_count = 0;
    cur_idx = 0;
    tick_count = 0;
}

int task_create(void (*fn)(void), uint32_t *stack, uint32_t words)
{
    if (task_count >= MAX_TASKS) return -1;
    tcbs[task_count].sp = port_init_stack(stack + words, fn);
    tcbs[task_count].state = TASK_READY;

    return task_count++;
}

/* Called from PendSV (assembly). Round-robin for now. */
void scheduler_next(void)
{
    cur_idx = (cur_idx + 1) % task_count;
    current_tcb = &tcbs[cur_idx];
}

void os_start(void)
{
    __asm volatile ("cpsid i");     /* no interrupts until first task is ready */
    cur_idx = 0;
    current_tcb = &tcbs[0];
    port_init_hw();
    port_start();                   /* enables interrupts, never returns */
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
