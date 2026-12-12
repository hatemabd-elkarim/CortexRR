/* The race demo: the key result for the report.
 *
 *   make clean && make APP=app/test_race.c run                            ->
 * FAIL: test_race   (updates are lost) make clean && make APP=app/test_race.c EXTRA_CFLAGS=-DUSE_MUTEX run   -> PASS: test_race   (counter is exactly
 * 20000)
 *
 * Two tasks each add 1 to a shared counter ITER times. "counter++" is really
 * three steps (read, add, write). The os_yield() between the read and the write
 * forces the task switch that makes the race show up every time. */
#include "mutex.h"
#include "rtos.h"
#include "uart.h"
#include "task.h"

#define ITER 10000
#define W 256
static uint32_t sa[W] __attribute__((aligned(8)));
static uint32_t sb[W] __attribute__((aligned(8)));
static uint32_t sm[W] __attribute__((aligned(8)));

static volatile int counter;
static volatile int done_a, done_b;
static mutex_t lock;

static void increment_once(void) {
#ifdef USE_MUTEX
  mutex_lock(&lock);
#endif
  int tmp = counter; /* read  */
  os_yield();        /* force a switch in the middle of the update */
  counter = tmp + 1; /* write */
#ifdef USE_MUTEX
  mutex_unlock(&lock);
#endif
}

static void worker_a(void) {
  for (int i = 0; i < ITER; i++)
    increment_once();
  done_a = 1;
  for (;;)
    task_delay(1000);
}
static void worker_b(void) {
  for (int i = 0; i < ITER; i++)
    increment_once();
  done_b = 1;
  for (;;)
    task_delay(1000);
}

static void put_uint(unsigned v) {
  char buf[12];
  int n = 0;
  do {
    buf[n++] = (char)('0' + v % 10);
    v /= 10;
  } while (v);
  while (n)
    uart_putc(buf[--n]);
}

static void monitor(void) {
  while (!(done_a && done_b))
    task_delay(10);

  uart_puts("final counter = ");
  put_uint((unsigned)counter);
  uart_puts(" (expected ");
  put_uint(2 * ITER);
  uart_puts(")\n");
  uart_puts(counter == 2 * ITER ? "PASS: test_race\n" : "FAIL: test_race\n");
  for (;;)
    task_delay(1000);
}

int main(void) {
  uart_init();
  os_init();
#ifdef USE_MUTEX
  uart_puts("race demo WITH mutex\n");
#else
  uart_puts("race demo WITHOUT mutex\n");
#endif
  mutex_init(&lock);
  task_create(worker_a, sa, W);
  task_create(worker_b, sb, W);
  task_create(monitor, sm, W);
  os_start();
  return 0;
}