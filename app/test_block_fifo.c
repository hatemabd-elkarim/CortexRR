/* make APP=app/test_block_fifo.c run      Expected last line: PASS:
 * test_block_fifo
 *
 * Three waiters join ONE waiting line with task_block_on_locked(); a controller
 * wakes them one by one with task_wake_first_locked().  It checks that:
 *   - blocked tasks really stop running
 *   - they wake in FIFO order and the helper returns the right TCB (this also
 * tests TCB_FROM_NODE)
 *   - waking an empty line returns NULL
 *   - blocking inside a critical section only switches when that section ends
 * (how sem_wait uses it) */
#include "port.h"
#include "rtos.h"
#include "task.h"
#include "uart.h"

#define STACK_WORDS 256
static uint32_t st1[STACK_WORDS] __attribute__((aligned(8)));
static uint32_t st2[STACK_WORDS] __attribute__((aligned(8)));
static uint32_t st3[STACK_WORDS] __attribute__((aligned(8)));
static uint32_t stc[STACK_WORDS] __attribute__((aligned(8)));

static list_t line;  /* the waiting line */
static list_t empty; /* a line nobody ever joins */

static tcb_t *volatile me[4];        /* me[id]: TCB of waiter id */
static volatile int before_block[4]; /* waiter reached the helper */
static volatile int between[4]; /* ran right after the helper returned, still
                                   inside the critical section */
static volatile int after_block[4]; /* waiter woke up */
static volatile int order[4];
static volatile int n_woke;
static int failures;

static void check(int cond, const char *what) {
  if (!cond) {
    failures++;
    uart_puts("FAIL: ");
    uart_puts(what);
    uart_puts("\n");
  }
}

static void record_wakeup(int id) {
  uint32_t s = port_enter_critical();
  order[n_woke++] = id;
  port_exit_critical(s);
  after_block[id] = 1;
}

static void wait_in_line(int id) {
  me[id] = task_current();
  before_block[id] = 1;

  uint32_t s = port_enter_critical();
  task_block_on_locked(&line);
  between[id] =
      1; /* must run BEFORE the switch: interrupts are still off here */
  port_exit_critical(s); /* the switch happens here */

  record_wakeup(id);
}

static void waiter1(void) {
  wait_in_line(1);
  for (;;)
    task_delay(1000);
}
static void waiter2(void) {
  wait_in_line(2);
  for (;;)
    task_delay(1000);
}
static void waiter3(void) {
  wait_in_line(3);
  for (;;)
    task_delay(1000);
}

static tcb_t *wake_first(list_t *l) {
  uint32_t s = port_enter_critical();
  tcb_t *t = task_wake_first_locked(l);
  port_exit_critical(s);
  return t;
}

static void controller(void) {
  task_delay(50); /* the waiters block within the first millisecond; idle runs
                     meanwhile */

  check(before_block[1] && before_block[2] && before_block[3],
        "all three waiters reached task_block_on_locked");
  check(!after_block[1] && !after_block[2] && !after_block[3],
        "a blocked task must not run");
  check(between[1] && between[2] && between[3],
        "code after task_block_on_locked must run before the switch");
  check(wake_first(&empty) == NULL, "waking an empty line must return NULL");

  for (int k = 1; k <= 3; k++) {
    tcb_t *t = wake_first(&line);
    check(t == me[k],
          "task_wake_first_locked must return the waiters in FIFO order");
    task_delay(20); /* let the woken task run */
    check(n_woke == k && order[k - 1] == k,
          "waiters must wake up in the order they blocked");
  }
  check(wake_first(&line) == NULL, "the line must be empty again");

  uart_puts(failures ? "FAIL: test_block_fifo\n" : "PASS: test_block_fifo\n");
  for (;;)
    task_delay(1000);
}

int main(void) {
  uart_init();
  os_init();
  list_init(&line);
  list_init(&empty);
  task_create(waiter1, st1, STACK_WORDS);
  task_create(waiter2, st2, STACK_WORDS);
  task_create(waiter3, st3, STACK_WORDS);
  task_create(controller, stc, STACK_WORDS);
  os_start();
  return 0;
}