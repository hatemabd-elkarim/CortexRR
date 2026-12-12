/* make APP=app/test_sem_counting.c run      Expected last line: PASS:
 * test_sem_counting A counting semaphore as a pool of 3 identical resources,
 * used by 5 workers (3 rounds each). At most 3 workers may hold a resource at
 * the same moment, and the pool must really get used up to 3. */
#include "port.h"
#include "rtos.h"
#include "sem.h"
#include "task.h"
#include "uart.h"

#define POOL 3
#define WORKERS 5
#define ROUNDS 3
#define W 256

static sem_t pool;
static volatile int inside, max_inside, finished;

static void enter(void) {
  uint32_t k = port_enter_critical();
  inside++;
  if (inside > max_inside)
    max_inside = inside;
  port_exit_critical(k);
}
static void leave(void) {
  uint32_t k = port_enter_critical();
  inside--;
  port_exit_critical(k);
}
static void finish(void) {
  uint32_t k = port_enter_critical();
  finished++;
  port_exit_critical(k);
}

static void worker(void) {
  for (int r = 0; r < ROUNDS; r++) {
    sem_wait(&pool);
    enter();
    task_delay(10); /* use the resource */
    leave();
    sem_post(&pool);
  }
  finish();
  for (;;)
    task_delay(1000);
}

static uint32_t st[WORKERS + 1][W] __attribute__((aligned(8)));

static void checker(void) {
  task_delay(500);
  int ok = (finished == WORKERS) && (max_inside == POOL) && (inside == 0);
  uart_puts(ok ? "PASS: test_sem_counting\n" : "FAIL: test_sem_counting\n");
  for (;;)
    task_delay(1000);
}

int main(void) {
  uart_init();
  os_init();
  sem_init(&pool, POOL);
  for (int i = 0; i < WORKERS; i++)
    task_create(worker, st[i], W);
  task_create(checker, st[WORKERS], W);
  os_start();
  return 0;
}