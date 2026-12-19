/* SPDX-License-Identifier: GPL-2.0-or-later */
#ifndef SETU_TIMER_H
#define SETU_TIMER_H
#include <linux/types.h>
struct setu_linux_owner;
/* Borrowed ONLY from the same real owned Domain::Batch in Rust service finish.
 * No C constructor, NULL/Bare fallback, native IRQ/clock or device permission. */
struct setu_linux_timer_delivery;
int setu_linux_timer_delivery_check(const struct setu_linux_timer_delivery *delivery,
                                    const struct setu_linux_owner *owner);
void setu_linux_timer_queue_current(void);
void setu_linux_timers_changed(void);
void setu_linux_timer_delivery_require(const struct setu_linux_timer_delivery *delivery);
/* Nominal labels only: timer_list expiry is jiffies; highres expiry remains
 * exact nanoseconds. Neither query attests physical minimum readiness. */
bool setu_linux_timers_next(unsigned long *expires);
bool setu_linux_hrtimers_next_ns(s64 *expires);
/* Actual canonical service/current/owned batch, balanced process entry. The
 * qualified private hard/soft callback producer supplies original C IRQ state.
 * No borrowed delivery may survive scheduling/reentry or Domain.finish. */
void setu_linux_timers_run(const struct setu_linux_timer_delivery *delivery);
void setu_linux_hrtimers_run_hard(const struct setu_linux_timer_delivery *delivery);
void setu_linux_hrtimers_run_soft(const struct setu_linux_timer_delivery *delivery);
#endif
