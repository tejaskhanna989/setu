/* SPDX-License-Identifier: GPL-2.0-or-later */
#ifndef SETU_AIR_PRECISE_H
#define SETU_AIR_PRECISE_H
/* Compiler implementation only: Metal's precise single-precision functions
 * and division in NIR. */
#include "compiler/nir/nir_builder.h"

/* A function of one lane. Those of one argument leave y unused. */
typedef nir_def *setu_air_precise_function(nir_builder *b, nir_def *x, nir_def *y);

/* `function` of each lane of x and y, of 32 bits, y possibly NULL. */
nir_def *setu_air_precise(nir_builder *b, setu_air_precise_function *function, nir_def *x,
                           nir_def *y);

setu_air_precise_function setu_air_precise_sin, setu_air_precise_cos, setu_air_precise_tan,
   setu_air_precise_sinpi, setu_air_precise_cospi, setu_air_precise_tanpi,
   setu_air_precise_asin, setu_air_precise_acos, setu_air_precise_atan,
   setu_air_precise_atan2, setu_air_precise_sinh, setu_air_precise_cosh,
   setu_air_precise_tanh, setu_air_precise_asinh, setu_air_precise_acosh,
   setu_air_precise_atanh, setu_air_precise_exp, setu_air_precise_exp2,
   setu_air_precise_exp10, setu_air_precise_log, setu_air_precise_log2,
   setu_air_precise_log10, setu_air_precise_pow, setu_air_precise_powr,
   setu_air_precise_sqrt, setu_air_precise_rsqrt, setu_air_precise_divide,
   setu_air_precise_fmod;

/* Functions of halves held in floats, in single precision, within Metal's
 * half bounds: x / y, x modulo y and the trigonometric functions. */
setu_air_precise_function setu_air_half_divide, setu_air_half_fmod, setu_air_half_sin,
   setu_air_half_cos, setu_air_half_tan, setu_air_half_sinpi, setu_air_half_cospi,
   setu_air_half_tanpi;

/* pow(x, y) from power, |x| to the y, as Metal's pow takes every other
 * operand: signs, zeros, infinities, NaNs, one and zero powers. */
nir_def *setu_air_pow_of(nir_builder *b, nir_def *x, nir_def *y, nir_def *power);
/* The length of x, or of x - y, as one lane. */
nir_def *setu_air_precise_length(nir_builder *b, nir_def *x, nir_def *y);
nir_def *setu_air_precise_normalize(nir_builder *b, nir_def *x);
#endif
