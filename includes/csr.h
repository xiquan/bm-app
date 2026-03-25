
/* SPDX-License-Identifier: GPL-2.0 */
/*
 * Copyright (c) 2025 RISCstar Solutions.
 *
 * Author: Raymond Mao <raymond.mao@riscstar.com>
 */

#ifndef _CSR_H
#define _CSR_H

static inline unsigned long csr_read_sstatus(void)
{
        unsigned long v;
        asm volatile("csrr %0, sstatus" : "=r"(v));
        return v;
}
static inline unsigned long csr_read_sie(void)
{
        unsigned long v;
        asm volatile("csrr %0, sie" : "=r"(v));
        return v;
}
static inline unsigned long csr_read_stvec(void)
{
        unsigned long v;
        asm volatile("csrr %0, stvec" : "=r"(v));
        return v;
}

static inline unsigned long csr_read_sepc(void)
{
        unsigned long v;
        asm volatile("csrr %0, sepc" : "=r"(v));
        return v;
}


static inline void csr_write_stvec(unsigned long v)
{
        asm volatile("csrw stvec, %0" :: "r"(v));
}

static inline unsigned long csr_read_scause(void)
{
        unsigned long v;
        asm volatile("csrr %0, scause" : "=r"(v));
        return v;
}

static inline unsigned long csr_read_stval(void)
{
        unsigned long v;
        asm volatile("csrr %0, stval" : "=r"(v));
        return v;
}

static inline unsigned long csr_read_sip(void)
{
        unsigned long v;
        asm volatile("csrr %0, sip" : "=r"(v));
        return v;
}

static inline void enable_seie(void)
{
        /* sie.SEIE = bit9 */
        asm volatile("csrs sie, %0" :: "r"(1UL << 9));
        /* sstatus.SIE = bit1 */
        asm volatile("csrs sstatus, %0" :: "r"(1UL << 1));
}

static inline void enable_ssie(void)
{
        /* sie.SSIE = bit1 */
        asm volatile("csrs sie, %0" :: "r"(1UL << 1));
        /* sstatus.SIE = bit1 */
        asm volatile("csrs sstatus, %0" :: "r"(1UL << 1));
}

#endif
