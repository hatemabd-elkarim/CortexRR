#ifndef PRINT_H
#define PRINT_H

#include <stdarg.h>

void kprintf(const char *fmt, ...);

#define LOG(fmt, ...) kprintf((fmt), ##__VA_ARGS__)

#endif
