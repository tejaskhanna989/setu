/* Checked opaque crypto adapter. Original Setu glue, GPL-2.0-or-later. */
#ifndef SETU_MBED_KX_H
#define SETU_MBED_KX_H
#include <stddef.h>
struct setu_mbed_kx;
typedef int (*setu_mbed_rng)(void *, unsigned char *, size_t);
/* kind 1: X25519; kind 2: secp256r1. Outputs stay unchanged on failure. */
int setu_mbed_kx_new(unsigned kind, setu_mbed_rng, void *,
                      struct setu_mbed_kx **, unsigned char *, size_t, size_t *);
int setu_mbed_kx_shared(struct setu_mbed_kx *, const unsigned char *, size_t,
                         setu_mbed_rng, void *, unsigned char *, size_t);
void setu_mbed_kx_free(struct setu_mbed_kx *);
#endif
