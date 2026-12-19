/* SPDX-License-Identifier: GPL-2.0-or-later */
#ifndef SETU_LEGACY_ELK_VALIDATE_H
#define SETU_LEGACY_ELK_VALIDATE_H
#include <stdbool.h>
struct elk_compiler;
bool setu_legacy_elk_code_valid(const struct elk_compiler *, const void *, unsigned);
#endif
