/* SPDX-License-Identifier: GPL-2.0 */
/*
 * Copyright (c) 2026 RISCstar Solutions.
 *
 * Author: Raymond Mao <raymond.mao@riscstar.com>
 */

#include <stdint.h>
#include "intc.h"
#include "sbi.h"
#include "uart.h"
#include "virq.h"

#define VIRQ_INVALID 0xffffffffU

static void handle_one_irq(uint32_t irq)
{
	uint32_t hwirq = intc_irq_to_hwirq(irq);

	sbi_printf("[VIRQ] Handle IRQ:%d, hwirq:%d\n", irq, hwirq);
	/* Drain the level device */
	if (hwirq == UART_HWIRQ)
		uart_drain_rx();
}

void sse_virq_handler_c(unsigned long hartidx, unsigned long arg)
{
	struct sbi_ret r;
	uint32_t hartid = (uint32_t)arg;

	sbi_printf("[VIRQ] SSE handler trapped (hartidx=%d, hartid=%d)\n",
		   hartidx, hartid);

	for (;;) {
		uint32_t irq;

		sbi_printf("[VIRQ] Pop IRQ via ecall\n");
		r = sbi_virq_pop();
		if (r.error) {
			/* '-2': OpenSBI didn't register VIRQ vendor ecall */
			sbi_printf("[VIRQ] Pop err=%ld val=%ld\n", r.error,
				   r.value);
			break;
		}
		if ((uint32_t)r.value == VIRQ_INVALID) {
			sbi_printf("[VIRQ] No pending IRQ in queue\n");
			break;
		}

		irq = (uint32_t)r.value;
		sbi_printf("[VIRQ] Pop IRQ:%d\n", irq);

		handle_one_irq(irq);

		/* Notify OpenSBI for complete */
		sbi_printf("[VIRQ] Complete IRQ via ecall\n");
		r = sbi_virq_complete(irq);
		sbi_printf("[VIRQ] Complete IRQ:%ld, ret=%ld\n", irq, r.error);

		if (r.error)
			return;
	}

	sbi_printf("[VIRQ] SSE complete\n");
	/* Complete SSE event */
	r = sbi_sse_complete(SBI_SSE_EVENT_LOCAL_SOFTWARE);
	sbi_printf("[VIRQ] SSE complete, ret=%ld\n", r.error);
}

__attribute__((naked)) void sse_virq_entry(void)
{
    __asm__ __volatile__(
        "addi sp, sp, -16\n"
        "sd   ra, 8(sp)\n"

        "mv   a0, a6\n"   /* hartidx */
        "mv   a1, a7\n"   /* arg */
        "call sse_virq_handler_c\n"

        "ld   ra, 8(sp)\n"
        "addi sp, sp, 16\n"
        "ret\n"
    );
}
