/* SPDX-License-Identifier: GPL-2.0-only */
/*
 * Copyright (C) 2015 Regents of the University of California
 * Copyright (c) 2020 Western Digital Corporation or its affiliates.
 * Copyright (c) 2025 RISCstar Solutions.
 */

#ifndef _SBI_H
#define _SBI_H

#include <stdint.h>
#include <stdarg.h>

struct sbi_ret {
        long error;
        long value;
};

/* place SBI call IDs here */
enum sbi_ext_id {
#ifdef CONFIG_RISCV_SBI_V01
        SBI_EXT_0_1_SET_TIMER = 0x0,
        SBI_EXT_0_1_CONSOLE_PUTCHAR = 0x1,
        SBI_EXT_0_1_CONSOLE_GETCHAR = 0x2,
        SBI_EXT_0_1_CLEAR_IPI = 0x3,
        SBI_EXT_0_1_SEND_IPI = 0x4,
        SBI_EXT_0_1_REMOTE_FENCE_I = 0x5,
        SBI_EXT_0_1_REMOTE_SFENCE_VMA = 0x6,
        SBI_EXT_0_1_REMOTE_SFENCE_VMA_ASID = 0x7,
        SBI_EXT_0_1_SHUTDOWN = 0x8,
#endif
        SBI_EXT_BASE = 0x10,
        SBI_EXT_TIME = 0x54494D45,
        SBI_EXT_IPI = 0x735049,
        SBI_EXT_RFENCE = 0x52464E43,
        SBI_EXT_HSM = 0x48534D,
        SBI_EXT_SRST = 0x53525354,
        SBI_EXT_SUSP = 0x53555350,
        SBI_EXT_PMU = 0x504D55,
        SBI_EXT_DBCN = 0x4442434E,
        SBI_EXT_STA = 0x535441,
        SBI_EXT_NACL = 0x4E41434C,
        SBI_EXT_FWFT = 0x46574654,
        SBI_EXT_MPXY = 0x4D505859,

        SBI_EXT_SSE = 0x535345,

        /* Experimentals extensions must lie within this range */
        SBI_EXT_EXPERIMENTAL_START = 0x08000000,
        SBI_EXT_EXPERIMENTAL_END = 0x08FFFFFF,

        /* Vendor extensions must lie within this range */
        SBI_EXT_VENDOR_START = 0x09000000,
        SBI_EXT_VENDOR_VIRQ = 0x0900524d,
        SBI_EXT_VENDOR_END = 0x09FFFFFF,
	SBI_EXT_TEST =  0x54455354,
};

enum sbi_ext_base_fid {
        SBI_EXT_BASE_GET_SPEC_VERSION = 0,
        SBI_EXT_BASE_GET_IMP_ID,
        SBI_EXT_BASE_GET_IMP_VERSION,
        SBI_EXT_BASE_PROBE_EXT,
        SBI_EXT_BASE_GET_MVENDORID,
        SBI_EXT_BASE_GET_MARCHID,
        SBI_EXT_BASE_GET_MIMPID,
};

enum sbi_ext_time_fid {
        SBI_EXT_TIME_SET_TIMER = 0,
};

enum sbi_ext_ipi_fid {
        SBI_EXT_IPI_SEND_IPI = 0,
};

enum sbi_ext_rfence_fid {
        SBI_EXT_RFENCE_REMOTE_FENCE_I = 0,
        SBI_EXT_RFENCE_REMOTE_SFENCE_VMA,
        SBI_EXT_RFENCE_REMOTE_SFENCE_VMA_ASID,
        SBI_EXT_RFENCE_REMOTE_HFENCE_GVMA_VMID,
        SBI_EXT_RFENCE_REMOTE_HFENCE_GVMA,
        SBI_EXT_RFENCE_REMOTE_HFENCE_VVMA_ASID,
        SBI_EXT_RFENCE_REMOTE_HFENCE_VVMA,
};

enum sbi_ext_vendor_virq_fid {
        SBI_EXT_VENDOR_VIRQ_POP = 0,
        SBI_EXT_VENDOR_VIRQ_COMPLETE,
};

enum sbi_ext_sse_fid {
        SBI_EXT_SSE_READ_ATTR = 0,
        SBI_EXT_SSE_WRITE_ATTR,
        SBI_EXT_SSE_REGISTER,
        SBI_EXT_SSE_UNREGISTER,
        SBI_EXT_SSE_ENABLE,
        SBI_EXT_SSE_DISABLE,
        SBI_EXT_SSE_COMPLETE,
        SBI_EXT_SSE_INJECT,
        SBI_EXT_SSE_HART_UNMASK,
        SBI_EXT_SSE_HART_MASK,
};

#define SBI_EXT_SECURE_ENTER 0x0
#define SBI_EXT_SECURE_EXIT  0x1

#define SBI_SSE_EVENT_LOCAL_SOFTWARE 0xffff0000UL
#define SBI_VIRQ_SSE_EVENT_ID   0

enum sbi_ext_hsm_fid {
        SBI_EXT_HSM_HART_START = 0,
        SBI_EXT_HSM_HART_STOP,
        SBI_EXT_HSM_HART_STATUS,
        SBI_EXT_HSM_HART_SUSPEND,
};

enum sbi_hsm_hart_state {
        SBI_HSM_STATE_STARTED = 0,
        SBI_HSM_STATE_STOPPED,
        SBI_HSM_STATE_START_PENDING,
        SBI_HSM_STATE_STOP_PENDING,
        SBI_HSM_STATE_SUSPENDED,
        SBI_HSM_STATE_SUSPEND_PENDING,
        SBI_HSM_STATE_RESUME_PENDING,
};

#ifdef CONFIG_RISCV_SBI_V01
void sbi_console_putchar(char ch);
void sbi_prints(const char *s);
void sbi_print_unsigned(uint64_t val, int base, int uppercase);
void sbi_print_signed(int64_t val);
void sbi_printf(const char *fmt, ...);
#endif

static inline struct sbi_ret sbi_legacy_ecall(uint64_t which,
                                              uint64_t arg0,
                                              uint64_t arg1,
                                              uint64_t arg2)
{
        register uint64_t a0 asm("a0") = arg0;
        register uint64_t a1 asm("a1") = arg1;
        register uint64_t a2 asm("a2") = arg2;
        register uint64_t a7 asm("a7") = which;

        asm volatile ("ecall"
                      : "+r"(a0), "+r"(a1)
                      : "r"(a2), "r"(a7)
                      : "memory");

        struct sbi_ret ret = {
                .error = (long)a0,
                .value = (long)a1,
        };

        return ret;
}

static inline struct sbi_ret sbi_ecall(uint64_t ext, uint64_t fid,
                                       uint64_t arg0, uint64_t arg1,
                                       uint64_t arg2, uint64_t arg3)
{
        register uint64_t a0 asm("a0") = arg0;
        register uint64_t a1 asm("a1") = arg1;
        register uint64_t a2 asm("a2") = arg2;
        register uint64_t a3 asm("a3") = arg3;
        register uint64_t a6 asm("a6") = fid;
        register uint64_t a7 asm("a7") = ext;

        asm volatile ("ecall"
                      : "+r"(a0), "+r"(a1)
                      : "r"(a2), "r"(a3), "r"(a6), "r"(a7)
                      : "memory");

        struct sbi_ret ret = {
                .error = (long)a0,
                .value = (long)a1,
        };

        return ret;
}

static inline uint64_t sbi_get_spec_version(void)
{
        struct sbi_ret ret =
                sbi_ecall(SBI_EXT_BASE, SBI_EXT_BASE_GET_SPEC_VERSION,
                          0, 0, 0, 0);
        return ret.value;
}

static inline uint64_t sbi_get_impl_id(void)
{
        struct sbi_ret ret =
                sbi_ecall(SBI_EXT_BASE, SBI_EXT_BASE_GET_IMP_ID,
                          0, 0, 0, 0);
        return ret.value;
}

static inline uint64_t sbi_get_impl_version(void)
{
        struct sbi_ret ret =
                sbi_ecall(SBI_EXT_BASE, SBI_EXT_BASE_GET_IMP_VERSION,
                          0, 0, 0, 0);
        return ret.value;
}

static inline uint64_t sbi_set_timer(uint64_t stime_value)
{
        struct sbi_ret ret =
                sbi_ecall(SBI_EXT_TIME, SBI_EXT_TIME_SET_TIMER,
                          stime_value, 0, 0, 0);
        return ret.error;
}

static inline struct sbi_ret sbi_virq_pop(void)
{
        return sbi_ecall(SBI_EXT_VENDOR_VIRQ, SBI_EXT_VENDOR_VIRQ_POP,
                         0, 0, 0, 0);
}

static inline struct sbi_ret sbi_virq_complete(uint32_t virq)
{
        return sbi_ecall(SBI_EXT_VENDOR_VIRQ, SBI_EXT_VENDOR_VIRQ_COMPLETE,
                         virq, 0, 0, 0);
}

static inline struct sbi_ret sbi_domain_secure_ex(void)
{
	return	sbi_ecall(SBI_EXT_TEST, SBI_EXT_SECURE_EXIT,
			  0, 0, 0, 0);
}

static inline struct sbi_ret sbi_sse_register(uint32_t event_id,
                                              uintptr_t handler,
                                              uintptr_t handler_arg)
{
        return sbi_ecall(SBI_EXT_SSE, SBI_EXT_SSE_REGISTER,
                         event_id, handler, handler_arg, 0);
}

static inline struct sbi_ret sbi_sse_enable(uint32_t event_id)
{
        return sbi_ecall(SBI_EXT_SSE, SBI_EXT_SSE_ENABLE,
                         event_id, 0, 0, 0);
}

static inline struct sbi_ret sbi_sse_complete(uint32_t event_id)
{
        return sbi_ecall(SBI_EXT_SSE, SBI_EXT_SSE_COMPLETE,
                         event_id, 0, 0, 0);
}

static inline struct sbi_ret sbi_sse_hart_unmask(void)
{
        return sbi_ecall(SBI_EXT_SSE, SBI_EXT_SSE_HART_UNMASK, 0, 0, 0, 0);
}

static inline struct sbi_ret sbi_base_probe(uint64_t ext)
{
        struct sbi_ret ret = sbi_ecall(SBI_EXT_BASE, SBI_EXT_BASE_PROBE_EXT,
                                       ext, 0, 0, 0);
	sbi_printf("EXT: %u [%s], probe res: %d\n", ext,
                   !ret.value?"Not Supported":"", (long)ret.value);

        return ret;
}

static inline struct sbi_ret sbi_fid_probe(uint64_t ext, uint64_t fid)
{
        struct sbi_ret ret = sbi_ecall(ext, fid, 0, 0, 0, 0);

        sbi_printf("EXT: %u, fid: %u [%s], err:%d, val:%d\n",
                   ext, fid, (ret.error == -2)?"Not Supported":"",
                   (long)ret.error, (long)ret.value);

        return ret;
}

#endif
