#include "port.h"
#include "uart.h"
#include <stdint.h>

static uint32_t read_primask(void) {
  uint32_t v;
  __asm volatile("mrs %0, primask" : "=r"(v));
  return v;
}

static int failures;

/* prints WHICH check failed, so you do not have to guess */
static void check(int cond, const char *what) {
  if (!cond) {
    failures++;
    uart_puts("FAIL: ");
    uart_puts(what);
    uart_puts("\n");
  }
}

int main(void) {
  uart_init();

  check(read_primask() == 0, "interrupts should start ON");

  uint32_t a = port_enter_critical();
  check(a == 0, "first enter should return old state 0 (was ON)");
  check(read_primask() == 1, "first enter should turn interrupts OFF");

  uint32_t b = port_enter_critical(); /* nested */
  check(b == 1, "nested enter should return old state 1 (was OFF)");
  check(read_primask() == 1, "nested enter should keep interrupts OFF");

  port_exit_critical(b);
  check(read_primask() == 1, "inner exit must NOT turn interrupts on");

  port_exit_critical(a);
  check(read_primask() == 0, "outer exit should turn interrupts ON again");

  uart_puts(failures ? "FAIL: test_critical\n" : "PASS: test_critical\n");
  for (;;)
    ;
}