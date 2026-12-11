
#include "rtos.h"
#include "task.h"
#include "uart.h"

#define STACK_WORDS 256

static uint32_t stack_a[STACK_WORDS] __attribute__((aligned(8)));
static uint32_t stack_b[STACK_WORDS] __attribute__((aligned(8)));

static tcb_t * volatile task_a_tcb = 0;

static volatile int task_a_resumed = 0;
static volatile int test_passed = 0;

static void task_a(void)
{
    uart_puts("Task A: Started\n");

    /* Save Task A's TCB so Task B can unblock it */
    task_a_tcb = task_current();

    uart_puts("Task A: Blocking now\n");

    task_block_current();

    /* This line should execute ONLY after unblocking */
    task_a_resumed = 1;

    uart_puts("Task A: Resumed after unblock\n");

    for (;;)
        os_yield();
}

static void task_b(void)
{
    uart_puts("Task B: Started\n");

    /* Task A should already be blocked */
    if (task_a_tcb == 0 ||
        task_a_tcb->state != TASK_BLOCKED) {
        uart_puts("FAIL: Task A did not block\n");
        for (;;)
            os_yield();
    }

    if (task_a_resumed != 0) {
        uart_puts("FAIL: Task A continued while blocked\n");
        for (;;)
            os_yield();
    }

    uart_puts("Task B: Unblocking Task A\n");

    task_unblock(task_a_tcb);

    /* Give Task A a chance to execute */
    os_yield();

    if (task_a_resumed == 1) {
        uart_puts("PASS: test_block\n");
        test_passed = 1;
    } else {
        uart_puts("FAIL: Task A did not resume\n");
    }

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
