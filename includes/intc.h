/* SPDX-License-Identifier: GPL-2.0 */
/*
 * Copyright (c) 2026 RISCstar Solutions.
 *
 * Author: Raymond Mao <raymond.mao@riscstar.com>
 */

#ifndef _INTC_H
#define _INTC_H

#include <stdint.h>

/*
 * Keep it simple for now: a fixed table. (Can be made dynamic later.)
 * hwirq 0 is reserved, wired controllers (e.g. APLIC), use source IDs in the
 * range 1..N, so the table is sized as (N + 1).
 */
#define INTC_MAX_HWIRQS  1025
#define INTC_MAX_IRQS    INTC_MAX_HWIRQS

enum {
	IRQ_RSVD = 0,
	IRQ_UART = 1,
};

uint32_t intc_irq_to_hwirq(uint32_t irq);
uint32_t intc_hwirq_to_irq(uint32_t hwirq);
void intc_map_irq(uint32_t irq, uint32_t hwirq);
void intc_unmap_irq(uint32_t irq);

#endif