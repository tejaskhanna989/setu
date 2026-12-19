/* SPDX-License-Identifier: GPL-2.0-or-later */
/* Owned transport for original kthread_create_info. No scheduler or WQ policy. */
#include <linux/completion.h>
#include <linux/err.h>
#include <linux/kthread.h>
#include <linux/sched/task.h>
#include <linux/refcount.h>
#include <linux/slab.h>
#include <linux/spinlock.h>
#include <setu/linux.h>
#include <setu/task.h>
#include <setu/managed.h>
#include <setu/managed_source.h>
struct setu_linux_managed_lease {
    const struct setu_linux_owner *owner;
    void *context;
    refcount_t refs;
    spinlock_t lock;
    bool queued, resolved, caller_returned, closed;
};
/* Supplied by the ORIGINAL derivative's one actual __kthread_create_on_node
 * implementation, not a separate worker/creator implementation. */
struct task_struct *setu_linux_original_managed_create(
    struct setu_linux_managed_lease *, int (*)(void *), void *);
static void notify(struct setu_linux_managed_lease *lease, unsigned int event, int result)
{
    setu_linux_managed_source_event(lease->context, lease, lease->owner, event, result);
}
bool setu_linux_managed_lease_get(struct setu_linux_managed_lease *lease,
    const struct setu_linux_owner *owner)
{
    unsigned long flags;
    bool got = false;
    if (!lease || lease->owner != owner)
        return false;
    spin_lock_irqsave(&lease->lock, flags);
    if (!lease->closed)
        got = refcount_inc_not_zero(&lease->refs);
    spin_unlock_irqrestore(&lease->lock, flags);
    return got;
}
void setu_linux_managed_lease_put(struct setu_linux_managed_lease *lease,
    const struct setu_linux_owner *owner)
{
    unsigned long flags;
    bool joined = false;
    if (!lease || lease->owner != owner)
        __builtin_trap();
    spin_lock_irqsave(&lease->lock, flags);
    /* Only Rust's actual initial owner may consume the final reference in the
     * checked source release below. Producer put never frees a context inline. */
    if (refcount_read(&lease->refs) <= 1)
        __builtin_trap();
    refcount_dec(&lease->refs);
    if (refcount_read(&lease->refs) == 1 && lease->resolved &&
        lease->caller_returned && !lease->closed) {
        lease->closed = true;
        joined = true;
    }
    spin_unlock_irqrestore(&lease->lock, flags);
    if (joined)
        notify(lease, SETU_MANAGED_PRODUCERS_JOINED, 0);
}
void *setu_linux_managed_lease_context(struct setu_linux_managed_lease *lease,
    const struct setu_linux_owner *owner)
{
    if (!lease || lease->owner != owner || !refcount_read(&lease->refs))
        __builtin_trap();
    return lease->context;
}
void setu_linux_managed_native_retired(struct setu_linux_managed_lease *lease,
    const struct setu_linux_owner *owner)
{
    if (!lease || lease->owner != owner)
        __builtin_trap();
    /* Actual source-side native record release, not a taskptr/PID inference. */
    notify(lease, SETU_MANAGED_NATIVE_RETIRED, 0);
}
void setu_linux_managed_source_get(struct setu_linux_managed_lease *lease)
{
    if (!setu_linux_managed_lease_get(lease, lease->owner))
        __builtin_trap();
}
void setu_linux_managed_source_put(struct setu_linux_managed_lease *lease)
{
    setu_linux_managed_lease_put(lease, lease->owner);
}
void setu_linux_managed_source_queued(struct setu_linux_managed_lease *lease)
{
    unsigned long flags;
    spin_lock_irqsave(&lease->lock, flags);
    if (lease->queued || lease->closed)
        __builtin_trap();
    lease->queued = true;
    spin_unlock_irqrestore(&lease->lock, flags);
}
void setu_linux_managed_source_outcome(struct setu_linux_managed_lease *lease,
    unsigned int event, int result)
{
    unsigned long flags;
    spin_lock_irqsave(&lease->lock, flags);
    if (lease->closed)
        __builtin_trap();
    if (event == SETU_MANAGED_CREATE_FAILED || event == SETU_MANAGED_CHILD_ABANDONED)
        lease->resolved = true;
    spin_unlock_irqrestore(&lease->lock, flags);
    notify(lease, event, result);
}
int setu_linux_managed_create(const struct setu_linux_owner *owner, void *context,
    int (*threadfn)(void *), struct setu_linux_managed_lease **output)
{
    struct setu_linux_managed_lease *lease;
    struct task_struct *task;
    unsigned long flags;
    int result;
    if (!output)
        __builtin_trap();
    *output = NULL;
    if (!context || !threadfn || setu_linux_require_current(owner) ||
        !setu_linux_quiescent())
        return -EPERM;
    lease = kzalloc_obj(*lease);
    if (!lease)
        return -ENOMEM; /* exact no C owner/create_info accepted */
    lease->owner = owner;
    lease->context = context;
    refcount_set(&lease->refs, 1); /* retained Rust-owned context */
    spin_lock_init(&lease->lock);
    *output = lease; /* before ANY actual source constructor/callback */
    setu_linux_managed_source_get(lease); /* real calling source frame */
    task = setu_linux_original_managed_create(lease, threadfn, context);
    /* IS_ERR restricts PTR_ERR to Linux's representable -MAX_ERRNO..-1. */
    result = IS_ERR(task) ? (int)PTR_ERR(task) : 0;
    if (!IS_ERR(task)) {
        /* Borrowed ORIGINAL create_info result, never Rust task adoption.
         * Child is parked before its first wake; pin only through real wake. */
        get_task_struct(task);
        spin_lock_irqsave(&lease->lock, flags);
        lease->resolved = true;
        spin_unlock_irqrestore(&lease->lock, flags);
        wake_up_process(task);
        put_task_struct(task); /* do NOT retain this across source_freed join */
    } else {
        spin_lock_irqsave(&lease->lock, flags);
        /* Source prequeue branch, not errno->NoChild. EINTR with queued=true
         * leaves late kthreadd/child outcomes and refs fully retained. */
        if (!lease->queued)
            lease->resolved = true;
        spin_unlock_irqrestore(&lease->lock, flags);
    }
    spin_lock_irqsave(&lease->lock, flags);
    lease->caller_returned = true;
    spin_unlock_irqrestore(&lease->lock, flags);
    notify(lease, SETU_MANAGED_CALLER_RETURNED, result);
    setu_linux_managed_source_put(lease); /* event only after real frame close */
    return result;
}
int setu_linux_managed_lease_release(struct setu_linux_managed_lease *lease,
    const struct setu_linux_owner *owner)
{
    unsigned long flags;
    if (setu_linux_require_current(owner) || !setu_linux_quiescent())
        return -EPERM;
    if (!lease || lease->owner != owner)
        return -EINVAL;
    spin_lock_irqsave(&lease->lock, flags);
    /* Actual one-shot source closure AND initial-owner uniqueness; the count
     * alone proves neither no child nor native/source callback completion. */
    if (!lease->closed || !lease->resolved || !lease->caller_returned ||
        refcount_read(&lease->refs) != 1) {
        spin_unlock_irqrestore(&lease->lock, flags);
        return -EAGAIN;
    }
    refcount_set(&lease->refs, 0);
    spin_unlock_irqrestore(&lease->lock, flags);
    kfree(lease); /* caller has independently joined any actual native child */
    return 0;
}
