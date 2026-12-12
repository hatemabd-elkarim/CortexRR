#include <stdarg.h>
#include "print.h"
#include "uart.h"

static void out_char(char c) {
    if (c == '\n') {
        uart_putc('\r');
    }
    uart_putc(c);
}

static void out_string(const char *s) {
    if (!s) {
        s = "(null)";
    }
    while (*s) {
        out_char(*s);
        s++;
    }
}

static void print_uint(unsigned int n, unsigned int base) {
    char buf[32];
    char *p = buf + sizeof(buf) - 1;
    *p = '\0';

    if (n == 0u) {
        *--p = '0';
    } else {
        while (n > 0u) {
            unsigned int digit = n % base;
            *--p = (digit < 10u) ? ('0' + (char)digit) : ('a' + (char)(digit - 10u));
            n /= base;
        }
    }

    out_string(p);
}

static void print_int(int n) {
    unsigned int mag;

    if (n < 0) {
        out_char('-');
        mag = 0u - (unsigned int)n;
    } else {
        mag = (unsigned int)n;
    }

    print_uint(mag, 10u);
}

void kprintf(const char *fmt, ...) {
    va_list args;

    if (!fmt) {
        return;
    }

    va_start(args, fmt);

    while (*fmt) {
        if (*fmt == '%') {
            fmt++;
            if (*fmt == '\0') {
                break;
            }
            switch (*fmt) {
                case 'd':
                    print_int(va_arg(args, int));
                    break;
                case 'u':
                    print_uint(va_arg(args, unsigned int), 10u);
                    break;
                case 'x':
                    print_uint(va_arg(args, unsigned int), 16u);
                    break;
                case 's':
                    out_string(va_arg(args, const char *));
                    break;
                case 'c':
                    out_char((char)va_arg(args, int));
                    break;
                case '%':
                    out_char('%');
                    break;
                default:
                    out_char('%');
                    out_char(*fmt);
                    break;
            }
        } else {
            out_char(*fmt);
        }
        fmt++;
    }

    va_end(args);
}