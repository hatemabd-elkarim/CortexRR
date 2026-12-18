/* Runs on your PC, not on the board (it compiles lib/print.c for the PC and compares it with snprintf):
 *   gcc -std=gnu11 -Wall -Wextra -Ilib -Ibsp -Ikernel tests/test_print_host.c -o /tmp/test_print_host && /tmp/test_print_host
 * Expected last line: 800016 checks against snprintf and hand-written cases, 0 mismatches */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <limits.h>
#include <stdarg.h>

static char cap[8192];
static int  caplen;
void uart_putc(char c) { cap[caplen++] = c; cap[caplen] = 0; }
void uart_puts(const char *s) { while (*s) uart_putc(*s++); }
void uart_init(void) {}

#include "print.c"                 /* the code under test, compiled for the PC */

static long checks, bad;
#define CHECK(expect, ...) do { caplen = 0; cap[0] = 0; kprintf(__VA_ARGS__); checks++; \
    if (strcmp(cap, expect) != 0) { bad++; if (bad < 8) printf("MISMATCH fmt=%s\n   got=[%s]\n  want=[%s]\n", #__VA_ARGS__, cap, expect); } } while (0)

int main(void)
{
    unsigned edge[] = {0,1,2,7,8,9,10,11,15,16,17,99,100,255,256,4095,4096,65535,65536,99999,100000,
                       1000000,2147483647u,2147483648u,2147483649u,4294967294u,4294967295u};
    char want[128];
    srand(42);
    for (int i = 0; i < 200000; i++) {
        unsigned u = (i < (int)(sizeof edge / sizeof edge[0])) ? edge[i] : ((unsigned)rand() << 16) ^ (unsigned)rand() ^ ((unsigned)rand() << 31);
        if (i % 7 == 0) u >>= (rand() % 32);                 /* many small and mid-size numbers too */
        int d = (int)u;
        snprintf(want, sizeof want, "%d", d);   CHECK(want, "%d", d);
        snprintf(want, sizeof want, "%u", u);   CHECK(want, "%u", u);
        snprintf(want, sizeof want, "%x", u);   CHECK(want, "%x", u);
        snprintf(want, sizeof want, "a%d|%u|0x%xz", d, u, u);  CHECK(want, "a%d|%u|0x%xz", d, u, u);   /* three args in one call */
    }
    CHECK("-2147483648", "%d", INT_MIN);
    CHECK("2147483647", "%d", INT_MAX);
    CHECK("0", "%x", 0u);
    CHECK("hi", "%s", "hi");
    CHECK("", "%s", "");
    CHECK("(null)", "%s", (char *)0);
    CHECK("Z", "%c", 'Z');
    CHECK("100%", "100%%");
    CHECK("a%b%", "a%%b%%");
    CHECK("tick 42, value 0xff, hi, -7\r\n", "tick %u, value 0x%x, %s, %d\n", 42u, 255u, "hi", -7);
    CHECK("a\r\nb\r\n", "a\nb\n");
    CHECK("abc", "abc%");                         /* a lone % at the end is dropped */
    CHECK("%q", "%q");                            /* unknown format is printed as it is */
    CHECK("%5", "%5");
    caplen = 0; cap[0] = 0; kprintf(NULL); checks++; if (caplen != 0) { bad++; puts("NULL fmt printed something"); }
    char longs[300]; memset(longs, 'x', 299); longs[299] = 0;
    CHECK(longs, "%s", longs);                    /* long strings are not truncated */
    printf("%ld checks against snprintf and hand-written cases, %ld mismatches\n", checks, bad);
    return bad != 0;
}