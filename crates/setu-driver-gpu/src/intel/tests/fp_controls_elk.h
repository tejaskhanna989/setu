/* SPDX-License-Identifier: GPL-2.0-or-later */
#ifndef SETU_INTEL_FP_CONTROLS_ELK_H
#define SETU_INTEL_FP_CONTROLS_ELK_H
#include <stdbool.h>
struct elk_compiler;
struct setu_intel_fp_stats {
    unsigned writes, clear, preserve, floating, conversions, swsb_syncs;
};
void setu_intel_elk_fp_control_stats(const struct elk_compiler *, const void *, unsigned,
                                     const char *, bool, struct setu_intel_fp_stats *);
#endif
