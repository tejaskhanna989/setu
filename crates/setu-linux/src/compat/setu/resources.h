/* SPDX-License-Identifier: GPL-2.0-or-later */
#ifndef SETU_RESOURCES_H
#define SETU_RESOURCES_H
#include <linux/types.h>
#define SETU_LINUX_RESOURCES_V1 1U
struct setu_linux_resource_request {
    u32 version;
    u32 bytes;
    u64 page_generation;
};
/* One kernel lifetime, on its actual exclusive native owner. Requires an
 * entered quiescent C lease and the retained canonical catalog. This initializes
 * the original UID/exec-state caches only, never a current or task resource graph.
 * A started initialization retains its catalog even on fatal/partial failure;
 * another instance cannot reset these globals. No teardown is provided until
 * complete original kernel-resource and producer shutdown exists. */
int setu_linux_resources_initialize(const struct setu_linux_resource_request *request);
/* Sets intel_graphics_stolen_res, before any driver registers. */
void setu_linux_set_graphics_stolen(u64 base, u64 size);
#endif
