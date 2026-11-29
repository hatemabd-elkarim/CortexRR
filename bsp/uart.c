#include <stdint.h>
#include "uart.h"

/* CMSDK UART0 on mps2-an385 */
#define UART0_BASE    0x40004000u
#define UART_DATA     (*(volatile uint32_t *)(UART0_BASE + 0x00))
#define UART_STATE    (*(volatile uint32_t *)(UART0_BASE + 0x04))
#define UART_CTRL     (*(volatile uint32_t *)(UART0_BASE + 0x08))
#define UART_BAUDDIV  (*(volatile uint32_t *)(UART0_BASE + 0x10))

void uart_init(void)
{
    UART_BAUDDIV = 16;   /* any value >= 16 works in QEMU */
    UART_CTRL = 1;       /* enable transmitter */
}

void uart_putc(char c)
{
    while (UART_STATE & 1) ;   /* wait while TX buffer is full */
    UART_DATA = (uint32_t)c;
}

void uart_puts(const char *s)
{
    while (*s) {
        if (*s == '\n') uart_putc('\r');
        uart_putc(*s++);
    }
}
