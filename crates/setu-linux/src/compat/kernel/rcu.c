// SPDX-License-Identifier: GPL-2.0-or-later
/* Context/lifetime checks around the selected original TinyRCU engine. */
#include <linux/interrupt.h>
#include <linux/irqflags.h>
#include <linux/preempt.h>
#include <linux/rcupdate.h>
#include <setu/atomic_callback.h>
#include <setu/allocation.h>
#include <setu/linux.h>
#include <setu/rcu.h>
#include <setu/task.h>

static_assert(IS_ENABLED(CONFIG_TINY_RCU));
static_assert(IS_ENABLED(CONFIG_TINY_SRCU));
static_assert(IS_ENABLED(CONFIG_PREEMPT_NONE));
static_assert(IS_ENABLED(CONFIG_PREEMPT_COUNT));
static_assert(!IS_ENABLED(CONFIG_SMP));
static_assert(!IS_ENABLED(CONFIG_PREEMPT_RT));

/* The original callback may free head. Save identity only; end never reads it.
 * The process/stack/lease and loaded callback image remain owned by the actual
 * Initial/Managed task and canonical KernelOwner, not this borrowed observer. */
static struct {
	const struct rcu_head *head;
	struct task_struct *task;
	struct setu_linux_lease lease;
	int count;
} callback;

bool setu_linux_rcu_callback_active(void)
{
	return callback.head != NULL;
}

bool setu_linux_rcu_callback_current(const struct rcu_head *head)
{
	return head && callback.head == head &&
	       setu_linux_atomic_softirq_dispatch_active() &&
	       setu_linux_current() == callback.task &&
	       preempt_count() == callback.count &&
	       setu_linux_lease_matches(&callback.lease);
}

void setu_linux_rcu_require_process(void)
{
	if (setu_linux_require_current(setu_linux_owner()) ||
	    !setu_linux_quiescent())
		__builtin_trap();
}

void setu_linux_rcu_callback_begin(const struct rcu_head *head)
{
	if (!head || callback.head ||
	    !setu_linux_atomic_softirq_dispatch_active() ||
	    ((unsigned int)preempt_count() & ~PREEMPT_MASK) != SOFTIRQ_OFFSET ||
	    irqs_disabled() || setu_linux_require_current(setu_linux_owner()))
		__builtin_trap();
	callback.head = head;
	callback.task = setu_linux_current();
	callback.count = preempt_count();
	setu_linux_lease_snapshot(&callback.lease);
}

void setu_linux_rcu_callback_end(const struct rcu_head *head)
{
	if (!setu_linux_rcu_callback_current(head))
		__builtin_trap();
	callback = (typeof(callback)){};
}

void setu_linux_rcu_finish(void)
{
	/* Explicit destruction boundary only. This is the original sentinel join
	 * of callbacks already queued, NOT all future self-enqueued generations.
	 * Stop/join every callback producer and retain callback data/code until its
	 * actual last callback completes. Scheduler/owner exit must not call this:
	 * the real completion wait may suspend this same retained source stack. */
	setu_linux_rcu_require_process();
	rcu_barrier();
}
