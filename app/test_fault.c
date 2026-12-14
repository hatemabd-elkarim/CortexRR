/* Deliberately crashes the program to test the HardFault handler.
 *   make clean && make APP=app/test_fault.c EXTRA_CFLAGS=-DFAULT_UNDEF    run
 *   make clean && make APP=app/test_fault.c EXTRA_CFLAGS=-DFAULT_NULLCALL run
 *   make clean && make APP=app/test_fault.c EXTRA_CFLAGS=-DFAULT_BUS      run
 * Add -DIN_MAIN to crash before the OS starts (the main stack is in use),
 * otherwise the crash happens inside a task (that task's own stack is in use).
 * Choose ONE of the three FAULT_ macros.
 */
#include <stdint.h>
#include "uart.h"
#include "rtos.h"

#define W 256
static uint32_t stk[W] __attribute__((aligned(8)));

static void do_fault(void)
{
#if defined(FAULT_UNDEF)
    uart_puts("about to fault: undefined instruction\n");
    __asm volatile ("udf #0");                             /* an instruction that does not exist */
#elif defined(FAULT_NULLCALL)
    uart_puts("about to fault: call through a NULL function pointer\n");
    void (*f)(void) = (void (*)(void))0;
    f();                                                   /* jumps to address 0: the Thumb bit is clear */
#elif defined(FAULT_BUS)
    uart_puts("about to fault: read from an address where nothing exists\n");
    volatile uint32_t *p = (volatile uint32_t *)0xA0000000u;
    uint32_t v = *p;
    (void)v;
#else
#error "choose one: -DFAULT_UNDEF, -DFAULT_NULLCALL or -DFAULT_BUS"
#endif
    uart_puts("NOT REACHED: the fault did not happen\n");
}

static void faulty_task(void) { do_fault(); for (;;) { } }

int main(void)
{
    uart_init();
#ifdef IN_MAIN
    do_fault();
#endif
    os_init();
    task_create(faulty_task, stk, W);
    os_start();
    return 0;
}
