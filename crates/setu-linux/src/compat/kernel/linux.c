// SPDX-License-Identifier: GPL-2.0-or-later
/* The execution Setu gives Linux code: one owner at a time, on one context
 * that nothing preempts or interrupts. */
#include <setu/catalogue.h>
#include <linux/bug.h>
#include <linux/irqflags.h>
#include <linux/panic.h>
#include <linux/bottom_half.h>
#include <linux/processor.h>
#include <linux/preempt.h>
#include <linux/thread_info.h>
#include <setu/atomic_callback.h>
#include <setu/linux.h>
#include <setu/page.h>
#include <setu/service.h>
#include <setu/task.h>

static const struct setu_linux_services no_services;
const struct setu_linux_owner setu_linux_bare = {.services = &no_services};

static bool running;
static const struct setu_linux_owner *owner;
/* Logical entry identity. A qualified task switch preserves this generation;
 * a complete exit/reenter always issues a fresh one, even for the same owner. */
static u64 entry_serial, entry_generation;
/* No interrupt reaches Linux code. This is only its simulated local state. */
static unsigned long irq_flags = ARCH_IRQ_ENABLED;
/* Linux headers keep actual nested atomic/read-side state here. */
struct thread_info setu_thread_info;

/* Only the task adapter calls these under the real same-CPU switch exclusion.
 * A suspended task retains its borrowed owner/context and critical metadata. */
void setu_linux_lease_snapshot(struct setu_linux_lease *lease)
{
	bool entered = __atomic_load_n(&running, __ATOMIC_ACQUIRE);
	if (entered != (owner != NULL) || entered != (entry_generation != 0))
		__builtin_trap();
	*lease = (struct setu_linux_lease){.owner = owner, .irq_flags = irq_flags,
		.generation = entry_generation};
}

bool setu_linux_lease_matches(const struct setu_linux_lease *lease)
{
	return __atomic_load_n(&running, __ATOMIC_ACQUIRE) == (lease->owner != NULL) &&
	       owner == lease->owner && irq_flags == lease->irq_flags &&
	       entry_generation == lease->generation &&
	       (lease->owner != NULL) == (lease->generation != 0);
}

void setu_linux_lease_suspend(const struct setu_linux_lease *lease)
{
	if (setu_linux_atomic_callback_active() || !setu_linux_lease_matches(lease))
		__builtin_trap();
	owner = NULL;
	entry_generation = 0;
	irq_flags = ARCH_IRQ_ENABLED;
	if (lease->owner)
		__atomic_store_n(&running, false, __ATOMIC_RELEASE);
}

bool setu_linux_lease_resume(const struct setu_linux_lease *lease)
{
	/* Validate the saved continuation before ANY mutation. The internal task
	 * state machine additionally owns resume-once/actual-owner authority. */
	if (setu_linux_atomic_callback_active() ||
	    (lease->owner != NULL) != (lease->generation != 0) ||
	    lease->generation > entry_serial ||
	    (lease->irq_flags != ARCH_IRQ_ENABLED && lease->irq_flags != ARCH_IRQ_DISABLED) ||
	    (!lease->owner && lease->irq_flags != ARCH_IRQ_ENABLED) || owner || entry_generation ||
	    irq_flags != ARCH_IRQ_ENABLED)
		return false;
	if (!lease->owner)
		return !__atomic_load_n(&running, __ATOMIC_ACQUIRE);
	bool expected = false;
	if (!__atomic_compare_exchange_n(&running, &expected, true, false,
					__ATOMIC_ACQUIRE, __ATOMIC_RELAXED))
		return false;
	owner = lease->owner;
	entry_generation = lease->generation;
	irq_flags = lease->irq_flags;
	return true;
}

bool setu_linux_try_enter(const struct setu_linux_owner *next)
{
	if (!next || !next->services || setu_linux_kernel_entry(next))
		__builtin_trap();
	bool expected = false;
	if (!__atomic_compare_exchange_n(&running, &expected, true, false,
					__ATOMIC_ACQUIRE, __ATOMIC_RELAXED))
		return false;
	if (owner || entry_generation || preempt_count() || irq_flags != ARCH_IRQ_ENABLED)
		__builtin_trap();
	if (entry_serial == ~(u64)0)
		__builtin_trap(); /* Never wrap/reissue a logical entry identity. */
	owner = next;
	entry_generation = ++entry_serial;
	return true;
}

void setu_linux_enter(const struct setu_linux_owner *next)
{
	/* A raw PAUSE, not cpu_relax(): this waits while another context holds
	 * the entry, whose owner and jiffies are not this wait's to touch. */
	while (!setu_linux_try_enter(next))
		asm volatile("pause" ::: "memory");
}

void setu_linux_exit(void)
{
	if (!setu_linux_quiescent())
		__builtin_trap();
	setu_linux_printk_flush();
	setu_linux_pages_finish();
	if (!setu_linux_quiescent())
		__builtin_trap();
	owner = NULL;
	entry_generation = 0;
	__atomic_store_n(&running, false, __ATOMIC_RELEASE);
}

/* cpu_relax() under an entry: one relax in 16 brings jiffies up to the
 * owner's clock, as Linux's tick would during the spin, so a loop that waits
 * on a jiffies bound ends when it should. That costs one clock read per 16
 * relaxes, only in loops that are already waiting. An owner without a clock
 * has no jiffies to move. */
void setu_linux_relax_tick(void)
{
	static unsigned int relaxes;
	const struct setu_linux_owner *current_owner = owner;
	if (!current_owner || ++relaxes % 16)
		return;
	if (current_owner->services->now_ns)
		setu_linux_jiffies_at(current_owner->services->now_ns(current_owner->context));
}

const struct setu_linux_owner *setu_linux_owner(void)
{
	if (!owner)
		__builtin_trap();
	return owner;
}

void setu_linux_unsupported(const char *operation)
{
	const struct setu_linux_owner *current_owner = setu_linux_owner();
	if (!current_owner->services->unsupported)
		__builtin_trap();
	current_owner->services->unsupported(current_owner->context, operation);
}

void setu_linux_warn(const char *file, int line, const char *condition, unsigned int flags)
{
	const struct setu_linux_owner *current_owner = setu_linux_owner();
	if (current_owner->services->warn)
		current_owner->services->warn(current_owner->context, file, line, condition);
	/* Same taint encoding consumed by original BUG_GET_TAINT. */
	add_taint(flags >> 8, LOCKDEP_STILL_OK);
}

/* A terminal selected-domain stop, not Linux panic/reboot/crash dumping. */
void setu_linux_fatal(const char *message)
{
	const struct setu_linux_owner *current_owner = setu_linux_owner();
	if (current_owner->services->log)
		current_owner->services->log(current_owner->context, LOGLEVEL_EMERG, message);
	/* The owner names the stop, where it has its own, instead of the trap. */
	if (current_owner->services->fatal)
		current_owner->services->fatal(current_owner->context, message);
	/* A returning logger or owner cannot turn this failure into a successful
	 * return. */
	__builtin_trap();
}

unsigned long arch_local_save_flags(void)
{
	(void)setu_linux_owner();
	return irq_flags;
}

void arch_local_irq_restore(unsigned long flags)
{
	(void)setu_linux_owner();
	if (flags != ARCH_IRQ_ENABLED && flags != ARCH_IRQ_DISABLED)
		__builtin_trap();
	irq_flags = flags;
	if (flags == ARCH_IRQ_ENABLED)
		setu_linux_printk_flush();
}

bool setu_linux_quiescent(void)
{
	(void)setu_linux_owner();
	return !setu_linux_atomic_callback_active() &&
	       !setu_linux_rcu_callback_active() &&
	       !preempt_count() && irq_flags == ARCH_IRQ_ENABLED;
}

/* Linux forbids sleeping in a kernel FPU section: x86's kernel_fpu_begin
 * disables bottom halves (preemption, as here, on RT), so the FPU registers
 * cannot be saved by a task switch. amdgpu's display core still allocates
 * with GFP_KERNEL there: dcn30_resource_construct builds Navi 21's and
 * Navi 22's whole resource pool between DC_FP_START and DC_FP_END. Linux's
 * slab serves such a request from its free lists without sleeping, and only
 * a debug kernel's might_sleep check reports it. The platform heap never
 * sleeps, reclaims or enters Linux's scheduler and touches no FPU or vector
 * register, so it serves the request as that slab does. Only plain
 * preemption counts may be held (DC adds one per nesting level): no bottom
 * half, interrupt or callback context, and interrupts on, as for any
 * blocking allocation. */
bool setu_linux_blocking_allocation_allowed(void)
{
	if (setu_linux_quiescent())
		return true;
	return setu_linux_kernel_fpu_open() && !setu_linux_atomic_callback_active() &&
	       !setu_linux_rcu_callback_active() &&
	       !((unsigned int)preempt_count() & ~PREEMPT_MASK) &&
	       irq_flags == ARCH_IRQ_ENABLED;
}

#ifdef SETU_LINUX_ENTRY_GENERATION_TEST
#include <setu/test.h>
static void exhaust_generation(void)
{
 entry_serial = ~(u64)0;
 setu_linux_enter(&setu_linux_bare);
}
int main(void)
{
 struct setu_linux_lease taskless, first, same, other, restored;
 setu_linux_lease_snapshot(&taskless);
 assert(!taskless.owner && !taskless.generation && setu_linux_lease_matches(&taskless));
 setu_linux_enter(&setu_linux_bare);
 setu_linux_lease_snapshot(&first);
 assert(first.owner == &setu_linux_bare && first.generation);
 setu_linux_exit();
 assert(!setu_linux_lease_matches(&first));
 setu_linux_enter(&setu_linux_bare);
 setu_linux_lease_snapshot(&same);
 assert(same.generation > first.generation && !setu_linux_lease_matches(&first));
 /* A task switch is continuation, unlike exit: an intervening owner gets a
  * fresh serial, then resume restores the exact saved logical entry. */
 setu_linux_lease_suspend(&same);
 setu_linux_lease_snapshot(&taskless);
 assert(!taskless.owner && !taskless.generation);
 const struct setu_linux_services services = {};
 const struct setu_linux_owner different = {.services=&services,.context=&other};
 setu_linux_enter(&different);
 setu_linux_lease_snapshot(&other);
 assert(other.owner==&different && other.generation > same.generation);
 setu_linux_exit();
 struct setu_linux_lease invalid = same;
 invalid.generation=0;
 assert(!setu_linux_lease_resume(&invalid) && setu_linux_lease_matches(&taskless));
 invalid=taskless; invalid.generation=first.generation;
 assert(!setu_linux_lease_resume(&invalid) && setu_linux_lease_matches(&taskless));
 invalid=same; invalid.generation=~(u64)0;
 assert(!setu_linux_lease_resume(&invalid) && setu_linux_lease_matches(&taskless));
 assert(setu_linux_lease_resume(&same));
 setu_linux_lease_snapshot(&restored);
 assert(restored.owner==same.owner && restored.generation==same.generation &&
	    setu_linux_lease_matches(&same) && !setu_linux_lease_matches(&other));
 assert(!setu_linux_lease_resume(&other) && setu_linux_lease_matches(&same));
 setu_linux_exit();
 assert(setu_test_traps(exhaust_generation));
 setu_linux_lease_snapshot(&taskless);
 assert(!taskless.owner && !taskless.generation);
 printf("Linux entry generation: real entry identity, task continuation and no wrap fixtures passed\n");
 return 0;
}
#endif
