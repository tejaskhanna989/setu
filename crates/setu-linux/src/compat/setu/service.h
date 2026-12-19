/* SPDX-License-Identifier: GPL-2.0-or-later */
#ifndef SETU_SERVICE_H
#define SETU_SERVICE_H
#include <linux/types.h>
#include <setu/timer.h>

/* Bring jiffies up to the clock and run expired timers and pending softirqs
 * on the owner's entered service task. Returns the next timer deadline, or
 * S64_MAX when no timer is armed. */
s64 setu_linux_service_run(const struct setu_linux_timer_delivery *delivery);

/* Bring jiffies up to the clock, as a resuming task does. */
void setu_linux_jiffies_refresh(void);

/* Bring jiffies forward to now, a sample of the owner's clock. */
void setu_linux_jiffies_at(s64 now);

/* Notify the mounted service after original source posts a softirq. */
void setu_linux_service_softirq_raised(void);

struct setu_linux_owner;

struct setu_linux_service_call {
	const struct setu_linux_owner *owner;
	void *context;
	/* Begin the next due batch; false when none is due. */
	bool (*begin)(void *context);
	/* The next line raised since the batch began, or a negative value. */
	int (*next_irq)(void *context);
	/* Complete the exact original primary service body after it returned. */
	void (*complete_irq)(void *context);
	/* Nonblocking process leaves, on this real service task in the owner. */
	void (*drain)(void *context);
	/* Rust takes the SAME owned Domain batch, creates its real scoped
	 * TimerDelivery, invokes service_run, then consumes Domain.finish. */
	void (*finish)(void *context);
	bool (*done)(void *context);
};

_Static_assert(sizeof(struct setu_linux_service_call) == 64, "Linux service call ABI");

/* The body of a service task, entered in call's owner until call is done. */
void setu_linux_service_loop(const struct setu_linux_service_call *call);

#endif
