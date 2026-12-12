/* Two tasks print whole lines to the same UART. Each character is followed by
 * os_yield() so a switch can happen in the middle of a line.
 *
 *   make clean && make APP=app/demo_uart_lock.c run                          ->
 * lines are MIXED (AABABBAB...) make clean && make APP=app/demo_uart_lock.c EXTRA_CFLAGS=-DUSE_LOCK run  -> every line is clean (AAAA... or BBBB...) */
#include "mutex.h"
#include "rtos.h"
#include "uart.h"
#include "task.h"

#define LINES 30
#define W 256
static uint32_t sa[W] __attribute__((aligned(8)));
static uint32_t sb[W] __attribute__((aligned(8)));

static mutex_t uart_lock;

static void print_line(char c) {
#ifdef USE_LOCK
  mutex_lock(&uart_lock);
#endif
  for (int i = 0; i < 20; i++) {
    uart_putc(c);
    os_yield();
  }
  uart_puts("\n");
#ifdef USE_LOCK
  mutex_unlock(&uart_lock);
#endif
}

static void task_a(void) {
  for (int i = 0; i < LINES; i++)
    print_line('A');
  for (;;)
    task_delay(1000);
}
static void task_b(void) {
  for (int i = 0; i < LINES; i++)
    print_line('B');
  for (;;)
    task_delay(1000);
}

int main(void) {
  uart_init();
  os_init();
  mutex_init(&uart_lock);
  task_create(task_a, sa, W);
  task_create(task_b, sb, W);
  os_start();
  return 0;
}