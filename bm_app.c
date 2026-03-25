/* SPDX-License-Identifier: GPL-2.0 */
/*
 * Copyright (c) 2025 RISCstar Solutions.
 *
 * Author: Raymond Mao <raymond.mao@riscstar.com>
 */

#include <stdint.h>
#include "csr.h"
#include "intc.h"
#include "sbi.h"
#include "timer.h"
#include "uart.h"
#include "virq.h"

uint32_t hartid;
uint32_t domainid;

static void print_opensbi_version(void)
{
	uint32_t spec = (uint32_t)sbi_get_spec_version();
	uint32_t impl = (uint32_t)sbi_get_impl_id();
	uint32_t iver = (uint32_t)sbi_get_impl_version();

	uint32_t spec_major = (spec >> 24) & 0xff;
	uint32_t spec_minor = spec & 0x00ffffff;

	uint32_t impl_major = (iver >> 16) & 0xffff;
	uint32_t impl_minor = iver & 0xffff;

	sbi_printf("SBI Spec Version: %u.%u\n", spec_major, spec_minor);

	if (impl == 1)
		sbi_printf("SBI Implementation: OpenSBI\n");
	else
		sbi_printf("SBI Implementation ID: %u\n", impl);

	sbi_printf("OpenSBI Version: %u.%u\n", impl_major, impl_minor);
}

void main(void)
{
	uint64_t ticks_per_second = 10000000ULL;
	long ret;
#ifdef SSE_INUSE
	struct sbi_ret r;
#endif
	register unsigned long a0 asm("a0");
	register unsigned long a1 asm("a1");

	/* a0 holds hartid on entry from OpenSBI */
	asm volatile("" : "=r"(a0));
	hartid = (uint32_t)a0;

	/* use a1 (domain ID) to determine whether we need to enable SSE/UART */
	asm volatile("" : "=r"(a1));
	domainid = (uint32_t)a1;

	sbi_printf("Welcome to OpenSBI bare-metal app!\n");
	print_opensbi_version();

	ret = timer_init(ticks_per_second, 0);
	if (!ret)
		sbi_printf("Init timer successfully %d ticks/s\n",
			   ticks_per_second);

	intc_map_irq(IRQ_UART, UART_HWIRQ);
	/* VIRQ 0 maps to UART RX in current DT routing. */
	intc_map_irq(0, UART_HWIRQ);

#ifdef SSE_INUSE
	if (domainid == UART_ISR_EXEC_DOMAIN) {
		r = sbi_sse_register(SBI_SSE_EVENT_LOCAL_SOFTWARE,
				     (uintptr_t)&sse_virq_entry,
				     (uintptr_t)hartid);
		sbi_printf("sse_register err=%ld val=%ld\n", r.error, r.value);

		r = sbi_sse_enable(SBI_SSE_EVENT_LOCAL_SOFTWARE);
		sbi_printf("sse_enable err=%ld val=%ld\n", r.error, r.value);

		r = sbi_sse_hart_unmask();
		sbi_printf("sse_unmask err=%ld val=%ld\n", r.error, r.value);

		/* Ensure S-mode software interrupts are enabled for SSE delivery */
		enable_ssie();
	}
#endif
	/* Enable SEIP handling in all domains to trigger VIRQ-driven switch */
	csr_write_stvec((unsigned long)&s_trap_entry);
	enable_seie();
	sbi_printf("SEIP enabled, stvec=%lx\n", csr_read_stvec());

	sbi_printf("Enable UART RX interrupt\n");
	uart_clear_rx();
	uart_enable_rx_irq();

	// enable_seie();
	// sbi_printf("stvec=%u\n", csr_read_stvec());
	// sbi_printf("sie=%u\n", csr_read_sie());
	// sbi_printf("sstatus=%u\n", csr_read_sstatus());
	sbi_printf("Setup done. Type keys now to trigger UART interrupts.\n");

	while (1)
		__asm__ volatile ("wfi");
}
