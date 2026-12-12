#include <limits.h>
#include "uart.h"
#include "print.h"
int main(void)
{
uart_init();
kprintf("zero: %d %u %x\n", 0, 0u, 0u);
kprintf("normal: %d %d\n", 42, -7);
kprintf("max: %u\n", 4294967295u);
kprintf("hex: %x\n", 0xDEADBEEFu);
kprintf("min: %d\n", INT_MIN);
kprintf("text: %s %c %%\n", "hi", 'Z');
kprintf("null: %s\n", (char *)0);
kprintf("prefix: 0x%x\n", 255u);
for (;;) ;
}