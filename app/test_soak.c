/* Soak / stress test: every kernel feature at once, for a long time, using all 8 task slots.
 *
 *   make clean && make APP=app/test_soak.c run                              (15 s)  -> PASS: test_soak
 *   make clean && make APP=app/test_soak.c EXTRA_CFLAGS=-DSOAK_TICKS=60000 run (60 s)
 *
 * Tasks: 2 producers + 2 consumers (bounded buffer: 2 semaphores + 1 mutex), 2 tasks that fight over a
 * mutex-protected counter, 1 sleeper, and a checker that verifies the invariants every 100 ms:
 *   - nothing is lost, duplicated or reordered (per producer)         - consumed never exceeds produced
 *   - no more items in flight than the buffer holds                    - no update of the shared counter is lost
 *   - a sleeping task never wakes early */
#include "uart.h"
#include "rtos.h"
#include "port.h"
#include "task.h"
#include "sem.h"
#include "mutex.h"

#ifndef SOAK_TICKS
#define SOAK_TICKS 15000
#endif
#define RING 8
#define W 256

static uint32_t stk[8][W] __attribute__((aligned(8)));

static sem_t   items, space;
static mutex_t ring_lock, count_lock;

static unsigned ring[RING];
static int head, tail;
static unsigned next_seq[2], expect_seq[2];          /* protected by ring_lock */
static volatile unsigned produced, consumed;          /* protected by critical sections */
static volatile unsigned shared_counter, k_local[2];
static volatile unsigned s_wakes, s_min = 0xFFFFFFFFu, s_max;
static volatile unsigned fail_code;                   /* 0 = everything fine */

static void bump(volatile unsigned *v) { uint32_t k = port_enter_critical(); (*v)++; port_exit_critical(k); }

static unsigned lcg(unsigned *s) { *s = *s * 1664525u + 1013904223u; return *s >> 8; }

static void producer(int pid)
{
    unsigned seed = 1000u + (unsigned)pid;
    for (;;) {
        sem_wait(&space);
        mutex_lock(&ring_lock);
        ring[head] = ((unsigned)pid << 24) | (next_seq[pid]++ & 0xFFFFFFu);
        head = (head + 1) % RING;
        if (lcg(&seed) & 1) os_yield();               /* switch while holding the mutex: forces contention */
        mutex_unlock(&ring_lock);
        sem_post(&items);
        bump(&produced);
        task_delay(lcg(&seed) % 4);
    }
}

static void consumer(int cid)
{
    unsigned seed = 5000u + (unsigned)cid;
    for (;;) {
        sem_wait(&items);
        mutex_lock(&ring_lock);
        unsigned v = ring[tail];
        tail = (tail + 1) % RING;
        unsigned pid = v >> 24, seq = v & 0xFFFFFFu;
        if (pid > 1 || seq != (expect_seq[pid]++ & 0xFFFFFFu)) fail_code = 1;   /* lost, duplicated or reordered */
        if (lcg(&seed) & 1) os_yield();
        mutex_unlock(&ring_lock);
        sem_post(&space);
        bump(&consumed);
        task_delay(lcg(&seed) % 4);
    }
}

static void fighter(int id)                           /* two of these hammer one mutex-protected counter */
{
    for (;;) {
        mutex_lock(&count_lock);
        unsigned t = shared_counter;
        os_yield();                                   /* a lost update would show up right here */
        shared_counter = t + 1;
        mutex_unlock(&count_lock);
        k_local[id]++;                                /* one writer each: no race */
    }
}

static void sleeper(void)
{
    for (;;) {
        unsigned t0 = os_tick_count();
        task_delay(7);
        unsigned d = os_tick_count() - t0;
        if (d < 7) fail_code = 3;                     /* woke early */
        if (d < s_min) s_min = d;
        if (d > s_max) s_max = d;
        s_wakes++;
    }
}

static void put_uint(unsigned v)
{
    char buf[12]; int n = 0;
    do { buf[n++] = (char)('0' + v % 10); v /= 10; } while (v);
    while (n) uart_putc(buf[--n]);
}
static void put_kv(const char *k, unsigned v) { uart_puts(k); put_uint(v); uart_putc(' '); }

static void checker(void)
{
    for (;;) {
        task_delay(100);
        uint32_t k = port_enter_critical();           /* a consistent snapshot */
        unsigned p = produced, c = consumed, sc = shared_counter, ks = k_local[0] + k_local[1];
        port_exit_critical(k);

        if (c > p)                         fail_code = 4;   /* consumed more than produced */
        if (p - c > RING + 2)              fail_code = 5;   /* more in flight than the ring (+2 producers) can hold */
        if (sc < ks || sc - ks > 2)        fail_code = 6;   /* a counter update was lost */

        if (fail_code || os_tick_count() >= SOAK_TICKS) {
            put_kv("ticks=", os_tick_count()); put_kv("produced=", p); put_kv("consumed=", c);
            put_kv("counter=", sc); put_kv("sleeper_wakes=", s_wakes);
            put_kv("sleep_min=", s_min); put_kv("sleep_max=", s_max); put_kv("fail_code=", fail_code);
            uart_puts("\n");
            uart_puts(fail_code ? "FAIL: test_soak\n" : "PASS: test_soak\n");
            for (;;) task_delay(1000);
        }
    }
}

static void p0(void) { producer(0); }
static void p1(void) { producer(1); }
static void c0(void) { consumer(0); }
static void c1(void) { consumer(1); }
static void f0(void) { fighter(0); }
static void f1(void) { fighter(1); }

int main(void)
{
    uart_init();
    os_init();
    sem_init(&items, 0);
    sem_init(&space, RING);
    mutex_init(&ring_lock);
    mutex_init(&count_lock);
    task_create(p0, stk[0], W); task_create(p1, stk[1], W);
    task_create(c0, stk[2], W); task_create(c1, stk[3], W);
    task_create(f0, stk[4], W); task_create(f1, stk[5], W);
    task_create(sleeper, stk[6], W);
    task_create(checker, stk[7], W);                  /* the 8th task: MAX_TASKS is fully used */
    os_start();
    return 0;
}