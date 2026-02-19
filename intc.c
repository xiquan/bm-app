/* SPDX-License-Identifier: GPL-2.0 */
/*
 * Copyright (c) 2026 RISCstar Solutions.
 *
 * Author: Raymond Mao <raymond.mao@riscstar.com>
 */

#include "intc.h"

static uint32_t irq_to_hwirq[INTC_MAX_IRQS];
static uint32_t hwirq_to_irq[INTC_MAX_HWIRQS];

uint32_t intc_irq_to_hwirq(uint32_t irq)
{
	uint32_t hwirq;

	if (!irq || irq >= INTC_MAX_IRQS)
		return 0;

	hwirq = irq_to_hwirq[irq];
	return hwirq ? hwirq : irq;
}

uint32_t intc_hwirq_to_irq(uint32_t hwirq)
{
	uint32_t irq;

	if (!hwirq || hwirq >= INTC_MAX_HWIRQS)
		return 0;

	irq = hwirq_to_irq[hwirq];
	return irq ? irq : hwirq;
}

void intc_map_irq(uint32_t irq, uint32_t hwirq)
{
	irq_to_hwirq[irq] = hwirq;
	hwirq_to_irq[hwirq] = irq;
}

void intc_unmap_irq(uint32_t irq)
{
	uint32_t hwirq;

	hwirq = irq_to_hwirq[irq];
	if (hwirq) {
		irq_to_hwirq[irq] = 0;
		if (hwirq < INTC_MAX_HWIRQS)
			hwirq_to_irq[hwirq] = 0;
	}
}
