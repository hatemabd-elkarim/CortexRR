#include "uart.h"
#include "rtos.h"

static uint32_t stackA[256] __attribute__((aligned(8)));
static uint32_t stackB[256] __attribute__((aligned(8)));

static void spin(void) { for (volatile int i = 0; i < 20000; i++) ; }

void taskA(void) { for (;;) { uart_putc('A'); spin(); } }
void taskB(void) { for (;;) { uart_putc('B'); spin(); } }

int main(void)
{
    uart_init();
    uart_puts("RTOS start\n");
    os_init();
    task_create(taskA, stackA, 256);
    task_create(taskB, stackB, 256);
    os_start();
    return 0;
}
