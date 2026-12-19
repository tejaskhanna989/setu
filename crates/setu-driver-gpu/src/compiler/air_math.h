/* SPDX-License-Identifier: GPL-2.0-or-later */
#ifndef SETU_AIR_MATH_H
#define SETU_AIR_MATH_H
/* Compiler implementation only: AIR's math, integer, conversion, derivative
 * and discard functions and LLVM's math intrinsics in NIR. */
#include "air_call.h"

/* Lowers a call of `callee`, named `name`. *result is the call's value, NULL
 * for void functions. */
enum setu_air_call_status setu_air_math_call(const struct setu_air_call_context *context,
                                               LLVMValueRef call, LLVMValueRef callee,
                                               const char *name, size_t name_bytes,
                                               nir_def **result);
#endif
