/* SPDX-License-Identifier: GPL-2.0-or-later */
#ifndef SETU_INTEL_DISPATCH_INTERNAL_H
#define SETU_INTEL_DISPATCH_INTERNAL_H
#include "dispatch.h"

struct setu_intel_gpgpu_encoder {
    size_t words;
    void (*pack)(uint32_t *, const struct setu_intel_gpgpu_dispatch *);
};

extern const struct setu_intel_gpgpu_encoder setu_intel_gpgpu_encoder_70;
extern const struct setu_intel_gpgpu_encoder setu_intel_gpgpu_encoder_75;
extern const struct setu_intel_gpgpu_encoder setu_intel_gpgpu_encoder_80;
extern const struct setu_intel_gpgpu_encoder setu_intel_gpgpu_encoder_90;
extern const struct setu_intel_gpgpu_encoder setu_intel_gpgpu_encoder_110;
extern const struct setu_intel_gpgpu_encoder setu_intel_gpgpu_encoder_120;

#endif
