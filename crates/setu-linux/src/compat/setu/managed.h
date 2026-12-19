/* SPDX-License-Identifier: GPL-2.0-or-later */
#ifndef SETU_MANAGED_KTHREAD_H
#define SETU_MANAGED_KTHREAD_H
#include <linux/types.h>
struct setu_linux_owner;
struct setu_linux_managed_lease;
/* Actual C-owned lease born only in PID1 managed_create, never a task pointer
 * adoption. Existing-ref get/put are bounded, allocation/wait/current-free.
 * Caller already owns a real live lease reference; root equality is only a
 * negative consistency check. Producer put cannot free Rust's initial owner. */
bool setu_linux_managed_lease_get(struct setu_linux_managed_lease *,
    const struct setu_linux_owner *);
void setu_linux_managed_lease_put(struct setu_linux_managed_lease *,
    const struct setu_linux_owner *);
void setu_linux_managed_native_retired(struct setu_linux_managed_lease *,
    const struct setu_linux_owner *);
void *setu_linux_managed_lease_context(struct setu_linux_managed_lease *,
    const struct setu_linux_owner *);
/* Source events describe actual private constructor branches. None alone
 * constructs native no-publication, callback completion or a source join. */
enum setu_linux_managed_event {
    SETU_MANAGED_WAIT_INTERRUPTED = 1,
    SETU_MANAGED_CREATE_FAILED,
    SETU_MANAGED_CHILD_ABANDONED,
    SETU_MANAGED_CALLBACK_SKIPPED,
    SETU_MANAGED_CALLER_RETURNED,
    SETU_MANAGED_NATIVE_RETIRED,
    SETU_MANAGED_PRODUCERS_JOINED,
};
void setu_linux_managed_source_event(void *context,
    struct setu_linux_managed_lease *, const struct setu_linux_owner *,
    unsigned int event, int result);
/* Actual PID1 source process ONLY. Returns a retained lease even when the
 * original creation wait reports EINTR; caller must not infer NoChild from
 * result. Context/code/job is retained BEFORE this may queue or block.
 * A negative return with *lease==NULL means constructor had no C allocation;
 * no original create_info was allocated/queued by that precise branch. */
int setu_linux_managed_create(const struct setu_linux_owner *, void *context,
    int (*threadfn)(void *), struct setu_linux_managed_lease **lease);
/* Actual C producer closure plus initial-owner uniqueness is checked here,
 * never inferred from errno/refcount alone. Called only by actual PID1 after
 * native child metadata/stack closure when any birth was associated. */
int setu_linux_managed_lease_release(struct setu_linux_managed_lease *,
    const struct setu_linux_owner *);
#endif
