#include <stdint.h>
#include "uart.h"
#include "port.h"

static uint32_t read_primask(void)
{
    uint32_t v;
    __asm volatile ("mrs %0, primask" : "=r"(v));
    return v;
}

int main(void)
{
    uart_init();
    int ok = 1;

    if (read_primask() != 0) ok = 0;            /* interrupts start ON */

    uint32_t a = port_enter_critical();
    if (read_primask() != 1 || a != 0) ok = 0;  /* now OFF, old state was ON */

    uint32_t b = port_enter_critical();         /* nested */
    if (read_primask() != 1 || b != 1) ok = 0;  /* old state was already OFF */

    port_exit_critical(b);
    if (read_primask() != 1) ok = 0;            /* must STAY off: outer section still open */

    port_exit_critical(a);
    if (read_primask() != 0) ok = 0;            /* now ON again */

    uart_puts(ok ? "PASS: test_critical\n" : "FAIL: test_critical\n");
    for (;;) ;
}