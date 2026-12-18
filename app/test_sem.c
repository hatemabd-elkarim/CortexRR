/* Build: make APP=app/test_sem.c run
 * Producer sends 1..N through a one-slot buffer. The consumer must receive
 * every value once, in order, and never read an empty buffer. */
#include "print.h"
#include "rtos.h"
#include "sem.h"
#include "task.h"
#include "uart.h"

#define N 20
#define STACK_WORDS 256
static uint32_t stack_prod[STACK_WORDS] __attribute__((aligned(8)));
static uint32_t stack_cons[STACK_WORDS] __attribute__((aligned(8)));

static sem_t items; /* counts filled slots (starts at 0) */
static sem_t space; /* counts free slots   (starts at 1) */
static volatile int buffer;

static void producer(void) {
  for (int i = 1; i <= N; i++) {
    sem_wait(&space);
    buffer = i;
    sem_post(&items);
  }
  for (;;)
    task_delay(1000);
}

static void consumer(void) {
  int ok = 1;
  for (int expected = 1; expected <= N; expected++) {
    sem_wait(&items);
    int v = buffer;
    sem_post(&space);
    if (v != expected) {
      kprintf("mismatch: got %d, expected %d\n", v, expected);
      ok = 0;
    }
  }
  kprintf(ok ? "PASS: test_sem\n" : "FAIL: test_sem\n");
  /* TODO (Task 3): add a second test with 2 consumers, or a buffer of 4 slots
   */
  for (;;)
    task_delay(1000);
}

int main(void) {
  uart_init();
  os_init();
  sem_init(&items, 0);
  sem_init(&space, 1);
  task_create(producer, stack_prod, STACK_WORDS);
  task_create(consumer, stack_cons, STACK_WORDS);
  os_start();
  return 0;
}