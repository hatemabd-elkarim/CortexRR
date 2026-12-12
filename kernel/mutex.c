#include "mutex.h"
#include "port.h"
#include "task.h"

/* Mutex (mutual exclusion lock) with an owner.
 *
 *   mutex_lock:   free      -> the caller becomes the owner
 *                 held      -> the caller joins the waiting line and blocks
 *   mutex_unlock: only the OWNER may unlock (anybody else is ignored).
 *                 The mutex is handed DIRECTLY to the first waiter (it is the
 * owner before it even runs again), or becomes free if nobody waits.
 *
 * Rules: not for interrupt handlers, never from the idle task, and locking a
 * mutex you already own is a bug (the task would wait for itself forever: a
 * deadlock). No priority inheritance: we have no priorities. */

void mutex_init(mutex_t *m) {
  m->owner = NULL;
  list_init(&m->waiters);
}

void mutex_lock(mutex_t *m) {
  uint32_t k = port_enter_critical();

  if (m->owner == NULL)
    m->owner = task_current(); /* free: take it */
  else
    task_block_on_locked(&m->waiters); /* held: wait. The switch happens when we
                                          leave the critical section */

  port_exit_critical(k);
}

void mutex_unlock(mutex_t *m) {
  uint32_t k = port_enter_critical();

  if (m->owner == task_current()) /* only the owner may unlock */
    m->owner = task_wake_first_locked(
        &m->waiters); /* hand over to the first waiter, or NULL = free */

  port_exit_critical(k);
}