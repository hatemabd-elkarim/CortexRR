#include "rtos.h"
#include "task.h"
#include "uart.h"

#define STACK_WORDS 256

static uint32_t stack_a[STACK_WORDS] __attribute__((aligned(8)));
static uint32_t stack_b[STACK_WORDS] __attribute__((aligned(8)));

static tcb_t * volatile task_a_tcb = 0;
static volatile int task_a_resumed = 0;

static void fail(const char *message)
{
    uart_puts(message);
    for (;;)
        os_yield();
}

static void task_a(void)
{
    uart_puts("Task A: Started\n");

    task_a_tcb = task_current();

    uart_puts("Task A: Blocking\n");
    task_block_current();

    task_a_resumed = 1;
    uart_puts("Task A: Resumed\n");

    for (;;)
        os_yield();
}

static void task_b(void)
{
    uart_puts("Task B: Started\n");

    /* Check that Task A is blocked */
    if (task_a_tcb == 0 ||
        task_a_tcb->state != TASK_BLOCKED)
        fail("FAIL: Task A is not BLOCKED\n");

    uart_puts("Test 1: Unblock NULL\n");
    task_unblock(NULL);

    /* Running task must not be changed */
    uart_puts("Test 2: Unblock RUNNING task\n");
    task_unblock(task_current());

    if (task_current()->state != TASK_RUNNING)
        fail("FAIL: RUNNING task state changed\n");

    /* Unblock the blocked task */
    uart_puts("Test 3: Unblock BLOCKED task\n");
    task_unblock(task_a_tcb);

    if (task_a_tcb->state != TASK_READY)
        fail("FAIL: Task A did not become READY\n");

    /* Try unblocking it again */
    uart_puts("Test 4: Unblock READY task again\n");
    task_unblock(task_a_tcb);

    if (task_a_tcb->state != TASK_READY)
        fail("FAIL: READY task state changed\n");

    /* Give Task A a chance to resume */
    os_yield();

    if (task_a_resumed)
        uart_puts("PASS: test_block_edge\n");
    else
        fail("FAIL: Task A did not resume\n");

    for (;;)
        os_yield();
}

int main(void)
{
    uart_init();
    os_init();

    task_create(task_a, stack_a, STACK_WORDS);
    task_create(task_b, stack_b, STACK_WORDS);

    os_start();

    return 0;
}
