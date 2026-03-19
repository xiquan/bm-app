/* SPDX-License-Identifier: GPL-2.0 */
/*
 * Copyright (c) 2026 RISCstar Solutions.
 *
 * Author: Raymond Mao <raymond.mao@riscstar.com>
 */

#ifndef _UART_H
#define _UART_H

#include <stdint.h>

#define UART_BASE   0x10000000UL  /* QEMU virt uart8250 */
#define UART_RBR    0x00          /* Receiver Buffer Register (read) */
#define UART_LSR    0x05          /* Line Status Register */
#define UART_LSR_DR (1u << 0)     /* Data Ready */

#define UART_HWIRQ 10
#define UART_IER   1
#define UART_IER_ERBFI (1u << 0)

#define UART_ISR_EXEC_DOMAIN 2

static inline uint8_t mmio_read8(uintptr_t addr)
{
        return *(volatile uint8_t *)addr;
}

static inline void mmio_write8(uintptr_t addr, uint8_t val)
{
        *(volatile uint8_t *)addr = val;
}

static inline int uart_rx_ready(void)
{
        return (mmio_read8(UART_BASE + UART_LSR) & UART_LSR_DR) ? 1 : 0;
}

static inline uint8_t uart_read_byte(void)
{
        return mmio_read8(UART_BASE + UART_RBR);
}

static inline void uart_enable_rx_irq(void)
{
        uint8_t ier = mmio_read8(UART_BASE + UART_IER);
        ier |= UART_IER_ERBFI;
        mmio_write8(UART_BASE + UART_IER, ier);
}

static inline void uart_clear_rx(void)
{
        while (mmio_read8(UART_BASE + UART_LSR) & UART_LSR_DR)
                mmio_read8(UART_BASE + UART_RBR);
}

static void uart_print_byte(uint8_t ch)
{
        sbi_printf("[UART] Got '%c'(0x%x)\n",
                   (ch >= 32 && ch < 127) ? ch : '.', ch);
}

/* Drain RX FIFO (For cleaning level-triggered interrupts) */
static inline void uart_drain_rx(void)
{
        while (uart_rx_ready())
                uart_print_byte(uart_read_byte());
}

#endif
