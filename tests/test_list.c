#include "list.h"
#include <assert.h>
#include <stdio.h>

static void test_empty(void) {
  list_t l;
  list_init(&l);
  assert(list_is_empty(&l));
  assert(list_pop_front(&l) == NULL);
}

static void test_fifo_order(void) {
  list_t l;
  node_t a, b, c;
  list_init(&l);
  list_push_back(&l, &a);
  list_push_back(&l, &b);
  list_push_back(&l, &c);
  assert(!list_is_empty(&l));
  assert(list_pop_front(&l) == &a);
  assert(list_pop_front(&l) == &b);
  assert(list_pop_front(&l) == &c);
  assert(list_is_empty(&l));
}

static void test_remove_middle(void) {
  list_t l;
  node_t a, b, c;
  list_init(&l);
  list_push_back(&l, &a);
  list_push_back(&l, &b);
  list_push_back(&l, &c);
  assert(list_remove(&l, &b) == 1);
  assert(list_pop_front(&l) == &a);
  assert(list_pop_front(&l) == &c);
  assert(list_is_empty(&l));
}

static void test_remove_tail_then_push(void) {
  list_t l;
  node_t a, b, c;
  list_init(&l);
  list_push_back(&l, &a);
  list_push_back(&l, &b);
  assert(list_remove(&l, &b) == 1); /* b was the tail */
  list_push_back(&l, &c); /* must go after a, not after the removed b */
  assert(list_pop_front(&l) == &a);
  assert(list_pop_front(&l) == &c);
  assert(list_is_empty(&l));
}

/* TODO: write these tests, then call each one from main():
 *   test_remove_head           (remove the first node, others keep their order)
 *   test_remove_only_element   (list becomes empty: head AND tail are NULL)
 *   test_remove_not_in_list    (returns 0, list unchanged)
 *   test_push_after_empty      (list works again after it became empty)
 *   test_reuse_node            (a popped node can be pushed again)
 */

int main(void) {
  test_empty();
  test_fifo_order();
  test_remove_middle();
  test_remove_tail_then_push();
  /* TODO: call the new tests here */
  puts("PASS: test_list");
  return 0;
}