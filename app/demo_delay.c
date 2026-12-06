#include "rtos.h"
#include "task.h"
#include "uart.h"

#define STACK_WORDS 256
static uint32_t stack_f[STACK_WORDS] __attribute__((aligned(8)));
static uint32_t stack_m[STACK_WORDS] __attribute__((aligned(8)));
static uint32_t stack_s[STACK_WORDS] __attribute__((aligned(8)));
static uint32_t stack_n[STACK_WORDS] __attribute__((aligned(8)));

static void task_f(void) {
  for (;;) {
    uart_putc('F');
    task_delay(100);
  }
}
static void task_m(void) {
  for (;;) {
    uart_putc('M');
    task_delay(200);
  }
}
static void task_s(void) {
  for (;;) {
    uart_putc('S');
    task_delay(500);
  }
}
static void task_n(void) {
  for (;;) {
    task_delay(1000);
    uart_putc('\n');
  }
}

int main(void) {
  uart_init();
  uart_puts("delay demo (one line = 1 second)\n");
  os_init();
  task_create(task_f, stack_f, STACK_WORDS);
  task_create(task_m, stack_m, STACK_WORDS);
  task_create(task_s, stack_s, STACK_WORDS);
  task_create(task_n, stack_n, STACK_WORDS);
  os_start();
  return 0;
}