/* SPDX-License-Identifier: GPL-2.0 */
/*
 * Copyright (c) 2026 RISCstar Solutions.
 *
 * Author: Raymond Mao <raymond.mao@riscstar.com>
 */

#include <stdint.h>
#include "csr.h"
#include "intc.h"
#include "sbi.h"
#include "uart.h"
#include "virq.h"

#define VIRQ_INVALID 0xffffffffU

extern uint32_t hartid;
extern uint32_t domainid;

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

void s_trap_handler_c(void)
{
	unsigned long scause = csr_read_scause();
	unsigned long xlen = sizeof(unsigned long) * 8;
	unsigned long intr_bit = 1UL << (xlen - 1);
	unsigned long code_mask = intr_bit - 1;
	unsigned long code = scause & code_mask;
	struct sbi_ret r;

	if (!(scause & intr_bit))
		return;

	/* S-mode external interrupt */
	if (code != 9)
		return;

	sbi_printf("[VIRQ] SEIP handler trapped\n");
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

		sbi_printf("[VIRQ] Complete IRQ via ecall\n");
		r = sbi_virq_complete(irq);

		if (r.error) {
			sbi_printf("[VIRQ] Complete IRQ:%ld, err=%ld\n", irq,
				   r.error);
			return;
		}
	}
}

__attribute__((naked, section(".trap"))) void s_trap_entry(void)
{
	__asm__ __volatile__(
		"addi sp, sp, -256\n"
		"sd   ra, 0(sp)\n"
		"sd   gp, 8(sp)\n"
		"sd   tp, 16(sp)\n"
		"sd   t0, 24(sp)\n"
		"sd   t1, 32(sp)\n"
		"sd   t2, 40(sp)\n"
		"sd   s0, 48(sp)\n"
		"sd   s1, 56(sp)\n"
		"sd   a0, 64(sp)\n"
		"sd   a1, 72(sp)\n"
		"sd   a2, 80(sp)\n"
		"sd   a3, 88(sp)\n"
		"sd   a4, 96(sp)\n"
		"sd   a5, 104(sp)\n"
		"sd   a6, 112(sp)\n"
		"sd   a7, 120(sp)\n"
		"sd   s2, 128(sp)\n"
		"sd   s3, 136(sp)\n"
		"sd   s4, 144(sp)\n"
		"sd   s5, 152(sp)\n"
		"sd   s6, 160(sp)\n"
		"sd   s7, 168(sp)\n"
		"sd   s8, 176(sp)\n"
		"sd   s9, 184(sp)\n"
		"sd   s10, 192(sp)\n"
		"sd   s11, 200(sp)\n"
		"sd   t3, 208(sp)\n"
		"sd   t4, 216(sp)\n"
		"sd   t5, 224(sp)\n"
		"sd   t6, 232(sp)\n"

		"call trap_debug_entry\n"

		"call s_trap_handler_c\n"

		"call trap_debug_exit\n"

		"ld   ra, 0(sp)\n"
		"ld   gp, 8(sp)\n"
		"ld   tp, 16(sp)\n"
		"ld   t0, 24(sp)\n"
		"ld   t1, 32(sp)\n"
		"ld   t2, 40(sp)\n"
		"ld   s0, 48(sp)\n"
		"ld   s1, 56(sp)\n"
		"ld   a0, 64(sp)\n"
		"ld   a1, 72(sp)\n"
		"ld   a2, 80(sp)\n"
		"ld   a3, 88(sp)\n"
		"ld   a4, 96(sp)\n"
		"ld   a5, 104(sp)\n"
		"ld   a6, 112(sp)\n"
		"ld   a7, 120(sp)\n"
		"ld   s2, 128(sp)\n"
		"ld   s3, 136(sp)\n"
		"ld   s4, 144(sp)\n"
		"ld   s5, 152(sp)\n"
		"ld   s6, 160(sp)\n"
		"ld   s7, 168(sp)\n"
		"ld   s8, 176(sp)\n"
		"ld   s9, 184(sp)\n"
		"ld   s10, 192(sp)\n"
		"ld   s11, 200(sp)\n"
		"ld   t3, 208(sp)\n"
		"ld   t4, 216(sp)\n"
		"ld   t5, 224(sp)\n"
		"ld   t6, 232(sp)\n"
		"addi sp, sp, 256\n"
		"sret\n"
	);
}

void trap_debug_entry(void)
{
	sbi_printf("[trap] enter: scause=%lx sepc=%lx stvec=%lx a0=%lx a1=%lx\n",
		   csr_read_scause(), csr_read_sepc(),
		   csr_read_stvec(),
		   (unsigned long)hartid,
		   (unsigned long)domainid);
}

void trap_debug_exit(void)
{
	sbi_printf("[trap] exit: sepc=%lx stvec=%lx a0=%lx a1=%lx\n",
		   csr_read_sepc(), csr_read_stvec(),
		   (unsigned long)hartid,
		   (unsigned long)domainid);
}
