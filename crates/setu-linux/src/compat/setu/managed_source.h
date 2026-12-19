/* SPDX-License-Identifier: GPL-2.0-or-later */
#ifndef SETU_MANAGED_SOURCE_H
#define SETU_MANAGED_SOURCE_H
#include <setu/managed.h>
/* Original private create_info/self lifetime hooks. Every caller already owns
 * the actual lease; source get/put do not adopt a raw task or kernel identity. */
void setu_linux_managed_source_get(struct setu_linux_managed_lease *);
void setu_linux_managed_source_put(struct setu_linux_managed_lease *);
void setu_linux_managed_source_queued(struct setu_linux_managed_lease *);
void setu_linux_managed_source_outcome(struct setu_linux_managed_lease *,
    unsigned int event, int result);
#endif
