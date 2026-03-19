/* SPDX-License-Identifier: GPL-2.0 */
/*
 * Copyright (c) 2025 RISCstar Solutions.
 *
 * Author: Raymond Mao <raymond.mao@riscstar.com>
 */

#include "sbi.h"

#ifdef CONFIG_RISCV_SBI_V01

extern uint32_t hartid;
extern uint32_t domainid;

void sbi_console_putchar(char ch)
{
	(void)sbi_legacy_ecall(SBI_EXT_0_1_CONSOLE_PUTCHAR,
			       (uint64_t)ch, 0, 0);
}

void sbi_prints(const char *s)
{
	while (*s) {
		if (*s == '\n')
			sbi_console_putchar('\r');  /* CRLF */
		sbi_console_putchar(*s++);
	}
}

void sbi_print_unsigned(uint64_t val, int base, int uppercase)
{
	char buf[32];
	const char *digits = uppercase ?
		"0123456789ABCDEF" : "0123456789abcdef";
	int i = 0;

	if (!val) {
		sbi_console_putchar('0');
		return;
	}

	while (val && i < (int)sizeof(buf)) {
		buf[i++] = digits[val % base];
		val /= base;
	}

	while (i--)
		sbi_console_putchar(buf[i]);
}

void sbi_print_signed(int64_t val)
{
	if (val < 0) {
		sbi_console_putchar('-');
		val = -val;
	}
	sbi_print_unsigned((uint64_t)val, 10, 0);
}

void sbi_printf(const char *fmt, ...)
{
	va_list ap;
	va_start(ap, fmt);

	sbi_prints("BM-APP ");
	sbi_prints("(domain ");
	sbi_print_unsigned(domainid, 10, 0);
	sbi_prints(", hart ");
	sbi_print_unsigned(hartid, 10, 0);
	sbi_prints("): ");

	while (*fmt) {
		if (*fmt != '%') {
			sbi_console_putchar(*fmt++);
			continue;
		}
		fmt++;  // skip '%'

		int long_mod = 0;
		if (*fmt == 'l') {
			long_mod = 1;
			fmt++;
		}

		switch (*fmt) {
		case '%':
			sbi_console_putchar('%');
			break;
		case 'c': {
			int c = va_arg(ap, int);

			sbi_console_putchar(c);
			break;
		}
		case 's': {
			const char *s = va_arg(ap, const char *);

			if (!s)
				s = "(null)";
			sbi_prints(s);
			break;
		}
		case 'd':
		case 'i': {
			int64_t v;

			if (long_mod)
				v = va_arg(ap, long);
			else
				v = va_arg(ap, int);

			sbi_print_signed(v);
			break;
		}
		case 'u': {
			uint64_t v;

			if (long_mod)
				v = va_arg(ap, unsigned long);
			else
				v = va_arg(ap, unsigned int);

			sbi_print_unsigned(v, 10, 0);
			break;
		}
		case 'x':
		case 'X': {
			uint64_t v;

			if (long_mod)
				v = va_arg(ap, unsigned long);
			else
				v = va_arg(ap, unsigned int);

			sbi_print_unsigned(v, 16, *fmt == 'X');
			break;
		}
		default:
			sbi_console_putchar('%');
			sbi_console_putchar(*fmt);
			break;
		}

		fmt++;
	}

	va_end(ap);
}

#endif
