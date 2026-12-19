/* SPDX-License-Identifier: GPL-2.0-or-later */
#ifndef SETU_LIBC_ALLOCA_H
#define SETU_LIBC_ALLOCA_H
#define alloca(size) __builtin_alloca(size)
#endif
