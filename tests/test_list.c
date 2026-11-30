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

static void test_remove_head(void) {
  list_t l;
  node_t a, b, c;
  list_init(&l);
  list_push_back(&l, &a);
  list_push_back(&l, &b);
  list_push_back(&l, &c);
  assert(list_remove(&l, &a) == 1); /* a was the head */
  assert(l.head == &b);
  assert(l.tail == &c);
  assert(list_pop_front(&l) == &b);
  assert(list_pop_front(&l) == &c);
  assert(list_is_empty(&l));
}

static void test_remove_only_element(void) {
  list_t l;
  node_t a;
  list_init(&l);
  list_push_back(&l, &a);
  assert(list_remove(&l, &a) == 1);
  assert(l.head == NULL); /* head AND tail must both be NULL */
  assert(l.tail == NULL);
  assert(list_is_empty(&l));
  assert(list_pop_front(&l) == NULL);
}

static void test_remove_not_in_list(void) {
  list_t l;
  node_t a, b, outsider;
  list_init(&l);

  /* removing from an empty list */
  assert(list_remove(&l, &outsider) == 0);
  assert(list_is_empty(&l));

  list_push_back(&l, &a);
  list_push_back(&l, &b);
  assert(list_remove(&l, &outsider) == 0);
  /* list must be unchanged */
  assert(l.head == &a);
  assert(l.tail == &b);
  assert(list_pop_front(&l) == &a);
  assert(list_pop_front(&l) == &b);
  assert(list_is_empty(&l));
}

static void test_push_after_empty(void) {
  list_t l;
  node_t a, b, c;
  list_init(&l);
  list_push_back(&l, &a);
  assert(list_pop_front(&l) == &a);
  assert(list_is_empty(&l));

  /* list must work again after becoming empty */
  list_push_back(&l, &b);
  list_push_back(&l, &c);
  assert(!list_is_empty(&l));
  assert(l.head == &b);
  assert(l.tail == &c);
  assert(list_pop_front(&l) == &b);
  assert(list_pop_front(&l) == &c);
  assert(list_is_empty(&l));
}

static void test_reuse_node(void) {
  list_t l;
  node_t a, b;
  list_init(&l);
  list_push_back(&l, &a);
  list_push_back(&l, &b);
  assert(list_pop_front(&l) == &a);
  assert(a.next == NULL); /* popped node is detached */

  list_push_back(&l, &a); /* push the same node again */
  assert(list_pop_front(&l) == &b);
  assert(list_pop_front(&l) == &a);
  assert(list_is_empty(&l));
}

int main(void) {
  test_empty();
  test_fifo_order();
  test_remove_middle();
  test_remove_tail_then_push();
  test_remove_head();
  test_remove_only_element();
  test_remove_not_in_list();
  test_push_after_empty();
  test_reuse_node();
  puts("PASS: test_list");
  return 0;
}