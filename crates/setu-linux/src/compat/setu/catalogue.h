/* SPDX-License-Identifier: GPL-2.0-or-later */
#ifndef SETU_LINUX_CATALOGUE_H
#define SETU_LINUX_CATALOGUE_H
#include <linux/types.h>
struct device;
struct setu_linux_owner;
/* One mount-lifetime kernel owner. A failed claim is never reset. */
int setu_linux_kernel_claim(const struct setu_linux_owner *owner);
#ifdef __linux__
/* Host-only process image and model page-table geometry. */
int setu_linux_kernel_claim_hosted(const struct setu_linux_owner *owner);
#endif
/* Actual native producer only, exact fresh claimed owner before Environment. */
int setu_linux_kernel_geometry_bind(const struct setu_linux_owner *owner,
                                   unsigned int actual_levels);
int setu_linux_kernel_geometry_ready(const struct setu_linux_owner *owner);
int setu_linux_kernel_geometry_storage(const struct setu_linux_owner *owner,
                                      unsigned long *addresses);
unsigned int setu_linux_task_initial_root_levels(void);
int setu_linux_kernel_ready(const struct setu_linux_owner *owner);
/* A refused partial Environment is not reusable; no global reset is proven. */
int setu_linux_kernel_environment(const struct setu_linux_owner *owner);
bool setu_linux_kernel_owner_allowed(const struct setu_linux_owner *owner);
int setu_linux_kernel_entry(const struct setu_linux_owner *owner);
/* Pre-entry task/WQ allocation also forbids adopting a legacy kernel later. */
int setu_linux_kernel_prepare_resource(void);
bool setu_linux_kernel_catalogue_active(void);
bool setu_linux_kernel_source_active(void);
bool setu_linux_kernel_hosted(void);
/* Root binding takes authority only on success. It retains no self-device ref.
 * Caller owns the initialized original device through publication/final put. */
int setu_linux_device_bind(struct device *dev, void *authority,
                           void (*release_authority)(void *));
int setu_linux_device_inherit(struct device *dev);
bool setu_linux_device_publish_allowed(struct device *dev);
void setu_linux_device_close(struct device *dev);
/* These are actual get_device/kobject references, not a context-lifetime grant.
 * A lease keeps an enrolled child's actual original root through final put. */
struct setu_linux_device_lease { struct device *device; const void *authority; };
int setu_linux_device_acquire(struct device *dev, struct setu_linux_device_lease *lease);
int setu_linux_device_release(struct setu_linux_device_lease *lease);
/* Remove lookup membership before foreign device release; finish afterwards
 * without touching the device, which the foreign callback may have freed. */
struct setu_linux_device_retirement { void *entry; };
bool setu_linux_device_release_begin(struct device *dev,
                                     struct setu_linux_device_retirement *retired);
void setu_linux_device_release_end(struct setu_linux_device_retirement *retired);
u64 setu_linux_device_quarantined_releases(void);
#endif
