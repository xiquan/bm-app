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

#define SBI_EXT_TEST   0x54455354
#define SBI_EXT_SECURE_ENTER 0x0
#define SBI_EXT_SECURE_EXIT  0x1

#define SBI_EXT_HSM                             0x48534D
#define SBI_EXT_HSM_HART_START                  0x0

#define PRV_U                           0
#define PRV_S                           1
#define PRV_M                           3

#define SSTATUS_VS 0x00000600  // Vector Status bits
#define SSTATUS_FS 0x00006000  // Float Status bits

void sbi_domain_secure_exit()
{
	struct sbi_ret r;
	r = sbi_domain_secure_ex();
	(void)r;
}

static void init_f_n_v()
{
	// 1. Enable FS and VS in sstatus (S-mode requirement)
	// We set them to 'Initial' (01) or 'Dirty' (11)
	unsigned long sstatus;
	__asm__ volatile ("csrr %0, sstatus" : "=r"(sstatus));
	sstatus |= (SSTATUS_VS | SSTATUS_FS);
	__asm__ volatile ("csrw sstatus, %0" :: "r"(sstatus));
}

__attribute__((noinline))
double fpu_test(double a, double b)
{
	double r;
	r = (a + b + a) / a;
	return r;
}

float test_float = 3.14159f;
static inline void vector_store(void)
{

	// Calculate buffer size for 8 vector registers (vlenb * 8)
	long vlenb;
	__asm__ volatile ("csrr %0, vlenb" : "=r"(vlenb));

	// 3. Initialize Registers
	// Load f10 with our test float and v8-v15 with a pattern
	__asm__ volatile (
			  "flw f10, %0\n\t"               // Load f10
			  "vsetvli t0, x0, e32, m8, ta, ma\n\t"
			  "li t1, 0xDEADC0DE\n\t"
			  "vmv.v.x v8, t1"                // Fill v8-v15 with pattern
			  : : "m"(test_float) : "t0", "t1", "f10", "v8");
}

static inline void vector_load(float *final_f, uint32_t *final_v_element)
{
	// We pull the restored values back into C variables to check them
	__asm__ volatile (
			  "fsw f10, %0\n\t"
			  "vsetvli t0, x0, e32, m1, ta, ma\n\t"
			  "vmv.x.s %1, v8"
			  : "=m"(*final_f), "=r"(*final_v_element) : : "t0"
			  );
}

void context_sw_test(void)
{
	init_f_n_v();
	// 2. Prepare data and buffers
	static volatile double x = 2.5, y = 3.1;
	static volatile double res = 0.0f;
	sbi_printf("[Secure] Hello Secure World.\n");
	res = fpu_test(x++, y++);

	sbi_printf("OpenSBI S-Mode App: FPU instruction done \n");
	sbi_printf("[S-Mode Secure F] value is ['%f']\n", res);

	// Vector test
	vector_store();

	sbi_domain_secure_exit();

	float final_f = 0;
	uint32_t final_v_element = 0;
	vector_load(&final_f, &final_v_element);

	if (final_f == test_float && final_v_element == 0xDEADC0DE) {
		sbi_printf("[S-Mode Secure V] Vector context success \n\n");
	} else {
		sbi_printf("[S-Mode Secure V] Vector context failed \n\n");
	}
}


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
			sbi_printf("[VIRQ] Pop err=%d val=%d\n", r.error,
				   r.value);
			break;
		}
		if (!r.value) {
			sbi_printf("[VIRQ] No pending IRQ in queue\n");

			context_sw_test();
			break;
		}

		irq = (uint32_t)r.value;
		sbi_printf("[VIRQ] Pop IRQ:%d\n", irq);

		handle_one_irq(irq);

		/* Notify OpenSBI for complete */
		sbi_printf("[VIRQ] Complete IRQ via ecall\n");
		r = sbi_virq_complete(irq);
		sbi_printf("[VIRQ] Complete IRQ:%d, ret=%d\n", irq, r.error);

		if (r.error)
			return;
	}

	/* Complete SSE event */
	r = sbi_sse_complete(SBI_SSE_EVENT_LOCAL_SOFTWARE);
	sbi_printf("[VIRQ] SSE complete, ret=%d\n", r.error);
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
