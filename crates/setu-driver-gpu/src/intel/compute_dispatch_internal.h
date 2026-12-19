/* SPDX-License-Identifier: GPL-2.0-or-later */
#ifndef SETU_INTEL_COMPUTE_DISPATCH_INTERNAL_H
#define SETU_INTEL_COMPUTE_DISPATCH_INTERNAL_H
#include "compute_dispatch.h"

struct setu_intel_compute_encoder {
    size_t words;
    void (*pack)(uint32_t *, const struct setu_intel_compute_dispatch *);
};
extern const struct setu_intel_compute_encoder setu_intel_compute_encoder_125;
extern const struct setu_intel_compute_encoder setu_intel_compute_encoder_200;
extern const struct setu_intel_compute_encoder setu_intel_compute_encoder_300;
extern const struct setu_intel_compute_encoder setu_intel_compute_encoder_350;
#endif
