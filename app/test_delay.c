#include "rtos.h"
#include "uart.h"
#include "task.h"

#define STACK_WORDS 256
#define LAT_DELAY 7
#define LAT_RUNS 40

static uint32_t stack_fast[STACK_WORDS] __attribute__((aligned(8)));
static uint32_t stack_mid[STACK_WORDS] __attribute__((aligned(8)));
static uint32_t stack_slow[STACK_WORDS] __attribute__((aligned(8)));
static uint32_t stack_lat[STACK_WORDS] __attribute__((aligned(8)));
static uint32_t stack_chk[STACK_WORDS] __attribute__((aligned(8)));

static volatile unsigned n_fast, n_mid, n_slow;
static volatile unsigned lat_min = 0xFFFFFFFFu, lat_max, lat_runs;

static void task_fast(void) {
  for (;;) {
    n_fast++;
    task_delay(100);
  }
}
static void task_mid(void) {
  for (;;) {
    n_mid++;
    task_delay(200);
  }
}
static void task_slow(void) {
  for (;;) {
    n_slow++;
    task_delay(500);
  }
}

static void task_lat(void) {
  for (int i = 0; i < LAT_RUNS; i++) {
    uint32_t t0 = os_tick_count();
    task_delay(LAT_DELAY);
    uint32_t d = os_tick_count() - t0; /* real ticks that passed */
    if (d < lat_min)
      lat_min = d;
    if (d > lat_max)
      lat_max = d;
    lat_runs++;
  }
  for (;;)
    task_delay(1000);
}

static void put_uint(unsigned v) {
  char buf[12];
  int n = 0;
  do {
    buf[n++] = (char)('0' + v % 10);
    v /= 10;
  } while (v);
  while (n)
    uart_putc(buf[--n]);
}
static void put_kv(const char *k, unsigned v) {
  uart_puts(k);
  put_uint(v);
  uart_putc(' ');
}
static int near(unsigned got, unsigned want) {
  return got + 1 >= want && got <= want + 1;
}

static void task_checker(void) {
  task_delay(1050); /* tasks started at tick ~0 */
  put_kv("fast=", n_fast);
  put_kv("mid=", n_mid);
  put_kv("slow=", n_slow);
  put_kv("lat_runs=", lat_runs);
  put_kv("lat_min=", lat_min);
  put_kv("lat_max=", lat_max);
  uart_puts("\n");

  int ok = near(n_fast, 11) && near(n_mid, 6) &&
           near(n_slow, 3)              /* 1. right wake-up counts   */
           && lat_runs == LAT_RUNS      /*    (and the latency task finished) */
           && lat_min >= LAT_DELAY      /* 2. never early            */
           && lat_max <= LAT_DELAY + 2; /* 3. (almost) on time       */
  uart_puts(ok ? "PASS: test_delay_simple\n" : "FAIL: test_delay_simple\n");
  for (;;)
    task_delay(1000);
}

int main(void) {
  uart_init();
  os_init();
  task_create(task_fast, stack_fast, STACK_WORDS);
  task_create(task_mid, stack_mid, STACK_WORDS);
  task_create(task_slow, stack_slow, STACK_WORDS);
  task_create(task_lat, stack_lat, STACK_WORDS);
  task_create(task_checker, stack_chk, STACK_WORDS);
  os_start();
  return 0;
}