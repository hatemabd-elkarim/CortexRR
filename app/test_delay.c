/* Build: make APP=app/test_delay.c 
 * Three tasks sleep for different times. In 1000 ticks they should wake up
 * about 11, 6 and 3 times (they also run once at tick 0). */
#include "uart.h"
#include "rtos.h"
#include "print.h"
#include "task.h"

#define STACK_WORDS 256
static uint32_t stack_fast[STACK_WORDS] __attribute__((aligned(8)));
static uint32_t stack_mid[STACK_WORDS]  __attribute__((aligned(8)));
static uint32_t stack_slow[STACK_WORDS] __attribute__((aligned(8)));
static uint32_t stack_chk[STACK_WORDS]  __attribute__((aligned(8)));

static volatile int n_fast, n_mid, n_slow;

static void task_fast(void) { for (;;) { n_fast++; LOG("fast (100)\n"); task_delay(100); } }
static void task_mid(void)  { for (;;) { n_mid++;  LOG("mid  (200)\n"); task_delay(200); } }
static void task_slow(void) { for (;;) { n_slow++; LOG("slow (500)\n"); task_delay(500); } }

static int near(int got, int want) { return got >= want - 1 && got <= want + 1; }

static void task_checker(void)
{
    task_delay(1050);
    kprintf("fast=%d mid=%d slow=%d\n", n_fast, n_mid, n_slow);
    if (near(n_fast, 11) && near(n_mid, 6) && near(n_slow, 3))
        kprintf("PASS: test_delay\n");
    else
        kprintf("FAIL: test_delay\n");
    for (;;) task_delay(1000);
}

int main(void)
{
    uart_init();
    os_init();
    task_create(task_fast, stack_fast, STACK_WORDS);
    task_create(task_mid,  stack_mid,  STACK_WORDS);
    task_create(task_slow, stack_slow, STACK_WORDS);
    task_create(task_checker, stack_chk, STACK_WORDS);
    os_start();
    return 0;
}