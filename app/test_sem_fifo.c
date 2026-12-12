/* make APP=app/test_sem_fifo.c run      Expected last line: PASS: test_sem_fifo
 * 3 tasks wait on one semaphore: they must wake in the order they waited.
 * A token posted while nobody waits must be KEPT (the next wait does not
 * block), and a post that wakes a waiter must NOT leave an extra token behind.
 */
#include "port.h"
#include "rtos.h"
#include "sem.h"
#include "task.h"
#include "uart.h"

#define W 256
static uint32_t s1[W] __attribute__((aligned(8)));
static uint32_t s2[W] __attribute__((aligned(8)));
static uint32_t s3[W] __attribute__((aligned(8)));
static uint32_t s4[W] __attribute__((aligned(8)));
static uint32_t sc[W] __attribute__((aligned(8)));

static sem_t sem;
static volatile int order[4], n, w4_passed;

static void rec(int id) {
  uint32_t k = port_enter_critical();
  order[n++] = id;
  port_exit_critical(k);
}

static void w1(void) {
  sem_wait(&sem);
  rec(1);
  for (;;)
    task_delay(1000);
}
static void w2(void) {
  sem_wait(&sem);
  rec(2);
  for (;;)
    task_delay(1000);
}
static void w3(void) {
  sem_wait(&sem);
  rec(3);
  for (;;)
    task_delay(1000);
}
static void w4(void) {
  task_delay(100);
  sem_wait(&sem);
  w4_passed = 1;
  for (;;)
    task_delay(1000);
}

static void ctl(void) {
  int ok;
  task_delay(30);
  ok = (n == 0); /* everybody is waiting */
  for (int k = 1; k <= 3; k++) {
    sem_post(&sem);
    task_delay(10);
    ok = ok && n == k && order[k - 1] == k; /* FIFO */
  }
  sem_post(&sem);  /* nobody waits: this token must be kept ... */
  sem_wait(&sem);  /* ... so this wait must NOT block */
  task_delay(150); /* w4 starts waiting at tick 100: the count must be 0 now */
  ok = ok && !w4_passed; /* (an extra token would let w4 through) */
  uart_puts(ok ? "PASS: test_sem_fifo\n" : "FAIL: test_sem_fifo\n");
  for (;;)
    task_delay(1000);
}

int main(void) {
  uart_init();
  os_init();
  sem_init(&sem, 0);
  task_create(w1, s1, W);
  task_create(w2, s2, W);
  task_create(w3, s3, W);
  task_create(w4, s4, W);
  task_create(ctl, sc, W);
  os_start();
  return 0;
}