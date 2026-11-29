#include "list.h"

void list_init(list_t *l) {
  /* TODO: head = tail = NULL */
  (void)l;
}

int list_is_empty(const list_t *l) {
  /* TODO: return 1 if empty, otherwise 0 */
  (void)l;
  return 1;
}

void list_push_back(list_t *l, node_t *n) {
  /* TODO: n->next = NULL, then append after tail (or become head if empty) */
  (void)l;
  (void)n;
}

node_t *list_pop_front(list_t *l) {
  /* TODO: remove and return head, or NULL if empty */
  (void)l;
  return NULL;
}

int list_remove(list_t *l, node_t *n) {
  /* TODO: walk the list keeping a "previous" pointer.
   * Cases: head, middle, tail, only element, not in list. */
  (void)l;
  (void)n;
  return 0;
}