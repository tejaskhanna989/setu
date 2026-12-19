/* SPDX-License-Identifier: GPL-2.0 */
/* Setu's arch: Linux's code is part of a larger image whose read-only data
 * has no pair of section bounds. Whether an address is immutable image data
 * is the platform's answer (setu_linux_is_rodata), which kstrdup_const
 * already takes; is_kernel_rodata gives the same one. */
#ifndef SETU_ASM_SECTIONS_H
#define SETU_ASM_SECTIONS_H
#include <linux/types.h>

bool setu_linux_is_rodata(const void *address);

#define is_kernel_rodata is_between_rodata_bounds
#include <asm-generic/sections.h>
#undef is_kernel_rodata

static inline bool is_kernel_rodata(unsigned long addr)
{
	return setu_linux_is_rodata((const void *)addr);
}
#endif
