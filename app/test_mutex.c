/* make APP=app/test_mutex.c run      Expected last line: PASS: test_mutex
 *
 * Checks the mutex rules (the race demo checks mutual exclusion itself):
 *   - lock makes the caller the owner
 *   - unlock by a task that is NOT the owner is ignored
 *   - unlock hands the mutex DIRECTLY to the first waiter (FIFO), before that
 * waiter even runs
 *   - after the last unlock the mutex is free, and locking a free mutex does
 * not block */
#include "mutex.h"
#include "port.h"
#include "rtos.h"
#include "task.h"
#include "uart.h"

#define W 256
static uint32_t sk[6][W] __attribute__((aligned(8)));

static mutex_t m;
static tcb_t
    *volatile who[5]; /* who[1] = A, who[2] = B, who[3] = C, who[4] = D */
static volatile int order[4], n_got;
static int failures;

static void check(int cond, const char *what) {
  if (!cond) {
    failures++;
    uart_puts("FAIL: ");
    uart_puts(what);
    uart_puts("\n");
  }
}

static void record(int id) {
  uint32_t s = port_enter_critical();
  order[n_got++] = id;
  port_exit_critical(s);
}

static void task_a(void) /* takes the mutex first and holds it for 100 ticks */
{
  who[1] = task_current();
  mutex_lock(&m);
  check(m.owner == who[1], "lock must make the caller the owner");

  task_delay(100); /* B, C, D queue up behind us; E tries to unlock */

  check(m.owner == who[1],
        "unlock by a non-owner must be ignored (A must still own the mutex)");
  check(n_got == 0, "waiters must stay blocked while A holds the mutex");

  mutex_unlock(&m);
  check(m.owner == who[2],
        "unlock must hand the mutex to the FIRST waiter (B) at once");
  for (;;)
    task_delay(1000);
}

static void waiter(int id, uint32_t start) {
  who[id] = task_current();
  task_delay(start); /* different start times: B joins the line first, then C,
                        then D */
  mutex_lock(&m);    /* blocks until the previous owner unlocks */
  check(m.owner == who[id], "a woken waiter must already own the mutex");
  record(id);
  mutex_unlock(&m);
  for (;;)
    task_delay(1000);
}

static void task_b(void) { waiter(2, 10); }
static void task_c(void) { waiter(3, 20); }
static void task_d(void) { waiter(4, 30); }

static void task_e(void) /* an intruder: unlocks a mutex it does not own */
{
  task_delay(50);
  mutex_unlock(&m);
  for (;;)
    task_delay(1000);
}

static void controller(void) {
  task_delay(300);
  check(n_got == 3 && order[0] == 2 && order[1] == 3 && order[2] == 4,
        "the waiters must get the mutex in FIFO order (B, C, D)");
  check(m.owner == NULL, "the mutex must be free after the last unlock");

  mutex_lock(&m);
  check(m.owner == task_current(), "locking a free mutex must not block");
  mutex_unlock(&m);
  check(m.owner == NULL,
        "the owner can unlock, and then the mutex is free again");

  uart_puts(failures ? "FAIL: test_mutex\n" : "PASS: test_mutex\n");
  for (;;)
    task_delay(1000);
}

int main(void) {
  uart_init();
  os_init();
  mutex_init(&m);
  task_create(task_a, sk[0],
              W); /* A first, so it takes the mutex before anybody else runs */
  task_create(task_b, sk[1], W);
  task_create(task_c, sk[2], W);
  task_create(task_d, sk[3], W);
  task_create(task_e, sk[4], W);
  task_create(controller, sk[5], W);
  os_start();
  return 0;
}