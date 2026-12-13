#include <stddef.h>
#include <stdint.h>
#include "uart.h"

/* System Control Block (SCB) fault status and address registers */
#define SCB_CFSR  (*(volatile uint32_t *)0xE000ED28u)
#define SCB_HFSR  (*(volatile uint32_t *)0xE000ED2Cu)
#define SCB_MMFAR (*(volatile uint32_t *)0xE000ED34u)
#define SCB_BFAR  (*(volatile uint32_t *)0xE000ED38u)

#define CFSR_MMARVALID (1u << 7)
#define CFSR_BFARVALID (1u << 15)

struct fault_bit {
    uint32_t mask;
    const char *name;
};

static const struct fault_bit cfsr_bits[] = {
    /* MMFSR (CFSR bits 7:0) */
    { 1u << 0,  "IACCVIOL"    },
    { 1u << 1,  "DACCVIOL"    },
    { 1u << 3,  "MUNSTKERR"   },
    { 1u << 4,  "MSTKERR"     },
    { 1u << 7,  "MMARVALID"   },
    /* BFSR (CFSR bits 15:8) */
    { 1u << 8,  "IBUSERR"     },
    { 1u << 9,  "PRECISERR"   },
    { 1u << 10, "IMPRECISERR" },
    { 1u << 11, "UNSTKERR"    },
    { 1u << 12, "STKERR"      },
    { 1u << 15, "BFARVALID"   },
    /* UFSR (CFSR bits 31:16) */
    { 1u << 16, "UNDEFINSTR"  },
    { 1u << 17, "INVSTATE"    },
    { 1u << 18, "INVPC"       },
    { 1u << 19, "NOCP"        },
    { 1u << 24, "UNALIGNED"   },
    { 1u << 25, "DIVBYZERO"   },
};

static const struct fault_bit hfsr_bits[] = {
    { 1u << 1,  "VECTTBL"  },
    { 1u << 30, "FORCED"   },
    { 1u << 31, "DEBUGEVT" },
};

static void put_hex32(uint32_t val)
{
    static const char hex[] = "0123456789abcdef";

    for (uint32_t i = 0u; i < 8u; i++) {
        uint32_t shift = (7u - i) * 4u;
        uart_putc(hex[(val >> shift) & 0xFu]);
    }
}

static void put_reg(const char *name, uint32_t val)
{
    uart_puts(name);
    uart_putc('=');
    put_hex32(val);
}

static __attribute__((used, noreturn)) void hard_fault_c(const uint32_t *frame,
                                                         uint32_t exc_return)
{
    uint32_t cfsr  = SCB_CFSR;
    uint32_t hfsr  = SCB_HFSR;
    uint32_t mmfar = SCB_MMFAR;
    uint32_t bfar  = SCB_BFAR;

    uart_puts("*** HARD FAULT ***\n");
    if ((exc_return & 4u) != 0u) {
        uart_puts("stack: PSP (a task)\n");
    } else {
        uart_puts("stack: MSP (kernel or interrupt)\n");
    }

    put_reg("R0",  frame[0]); uart_puts("  ");
    put_reg("R1",  frame[1]); uart_puts("  ");
    put_reg("R2",  frame[2]); uart_puts("  ");
    put_reg("R3",  frame[3]); uart_puts("\n");

    put_reg("R12", frame[4]); uart_puts("  ");
    put_reg("LR",  frame[5]); uart_puts("  ");
    put_reg("PC",  frame[6]); uart_puts("  ");
    put_reg("PSR", frame[7]); uart_puts("\n");

    put_reg("CFSR", cfsr);    uart_puts("  ");
    put_reg("HFSR", hfsr);    uart_puts("\n");

    if ((cfsr & CFSR_BFARVALID) != 0u) {
        put_reg("BFAR", bfar);
        uart_puts("\n");
    }
    if ((cfsr & CFSR_MMARVALID) != 0u) {
        put_reg("MMFAR", mmfar);
        uart_puts("\n");
    }

    uart_puts("cause:");
    for (size_t i = 0u; i < sizeof(cfsr_bits) / sizeof(cfsr_bits[0]); i++) {
        if ((cfsr & cfsr_bits[i].mask) != 0u) {
            uart_putc(' ');
            uart_puts(cfsr_bits[i].name);
        }
    }
    for (size_t i = 0u; i < sizeof(hfsr_bits) / sizeof(hfsr_bits[0]); i++) {
        if ((hfsr & hfsr_bits[i].mask) != 0u) {
            uart_putc(' ');
            uart_puts(hfsr_bits[i].name);
        }
    }
    uart_puts("\n");

    for (;;) {
    }
}

__attribute__((naked)) void HardFault_Handler(void)
{
    __asm__ volatile (
        "tst lr, #4      \n"
        "ite eq          \n"
        "mrseq r0, msp   \n"
        "mrsne r0, psp   \n"
        "mov r1, lr      \n"
        "b hard_fault_c  \n"
    );
}
