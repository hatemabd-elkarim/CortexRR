/* A binary semaphore protecting a shared counter (resource synchronization).
 *
 *   make APP=app/test_sem_protect.c run                          -> PASS:
 * test_sem_protect  (counter is exactly 4000) make APP=app/test_sem_protect.c
 * EXTRA_CFLAGS=-DNO_LOCK run   -> FAIL: test_sem_protect  (updates are lost)
 *
 * Two tasks each add 1 to the counter ITER times. The os_yield() between the
 * read and the write forces the task switch that makes the race show up every
 * time. */
#include "rtos.h"
#include "sem.h"
#include "task.h"
#include "uart.h"

#define ITER 2000
#define W 256
static uint32_t sa[W] __attribute__((aligned(8)));
static uint32_t sb[W] __attribute__((aligned(8)));
static uint32_t sm[W] __attribute__((aligned(8)));

static volatile int counter, done_a, done_b;
static sem_t lock;

static void bump(void) {
#ifndef NO_LOCK
  sem_wait(&lock);
#endif
  int tmp = counter; /* read */
  os_yield();        /* force a switch in the middle of the update */
  counter = tmp + 1; /* write */
#ifndef NO_LOCK
  sem_post(&lock);
#endif
}

static void worker_a(void) {
  for (int i = 0; i < ITER; i++)
    bump();
  done_a = 1;
  for (;;)
    task_delay(1000);
}
static void worker_b(void) {
  for (int i = 0; i < ITER; i++)
    bump();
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
  uart_puts(counter == 2 * ITER ? "PASS: test_sem_protect\n"
                                : "FAIL: test_sem_protect\n");
  for (;;)
    task_delay(1000);
}

int main(void) {
  uart_init();
  os_init();
  sem_init(&lock, 1);
  task_create(worker_a, sa, W);
  task_create(worker_b, sb, W);
  task_create(monitor, sm, W);
  os_start();
  return 0;
}