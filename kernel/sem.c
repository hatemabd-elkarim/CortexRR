#include "sem.h"
#include "port.h"
#include "task.h"

/* Counting semaphore (a binary semaphore is one that starts at 1 and is never
 * posted above 1).
 *
 *   sem_wait: count > 0  -> take a token and go on
 *             count == 0 -> join the waiting line and block
 *   sem_post: somebody waits -> give the token DIRECTLY to the first waiter
 * (count stays 0) nobody waits   -> count++
 *
 * The check and the blocking happen inside ONE critical section, so a sem_post
 * can never slip in between "count is 0" and "go to sleep".
 * Not for interrupt handlers, and never from the idle task. */

void sem_init(sem_t *s, int count) {
  s->count = count;
  list_init(&s->waiters);
}

void sem_wait(sem_t *s) {
  uint32_t k = port_enter_critical();

  if (s->count > 0)
    s->count--;
  else
    task_block_on_locked(&s->waiters); /* the switch happens when we leave the
                                          critical section */

  port_exit_critical(k);
}

void sem_post(sem_t *s) {
  uint32_t k = port_enter_critical();

  if (task_wake_first_locked(&s->waiters) == NULL)
    s->count++; /* nobody was waiting: keep the token */

  port_exit_critical(k);
}