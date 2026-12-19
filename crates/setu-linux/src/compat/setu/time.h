/* SPDX-License-Identifier: GPL-2.0-or-later */
#ifndef SETU_TIME_H
#define SETU_TIME_H
#include <linux/types.h>
struct setu_linux_owner;
struct task_struct;
/* Read actual same-owner boottime. Refusal leaves the output unchanged. */
int setu_linux_boottime_ns(s64 *now);
/* Produced only by the actual minimum factory, with owned source/root/code.
 * Operations validate same original current/owner. All failures are terminal;
 * no operation returns a successful physical grant after source failure. */
struct setu_linux_minimum_deadline {
    bool (*ready)(struct setu_linux_minimum_deadline *deadline);
    s64 (*wake_ns)(struct setu_linux_minimum_deadline *deadline);
    u64 (*remaining_quanta_ceil)(struct setu_linux_minimum_deadline *deadline, u64 quantum_us);
    void (*release)(struct setu_linux_minimum_deadline *deadline);
};
_Static_assert(sizeof(struct setu_linux_minimum_deadline) == 32, "minimum deadline ABI");
/* Actual source provenance guard, not pointer identity as authority. */
struct task_struct *setu_linux_minimum_task(const struct setu_linux_owner *owner);
/* One original relative minimum; early=true preserves schedule_timeout's
 * explicit wake semantics. Return0 only after actual ready; otherwise a
 * checked positive conservative count in the original counter domain. */
enum setu_linux_minimum_wake {
    SETU_MINIMUM_STRICT,
    SETU_MINIMUM_EARLY,
    SETU_MINIMUM_SIGNAL,
};
u64 setu_linux_minimum_sleep(u64 minimum_us, unsigned int state,
                             enum setu_linux_minimum_wake wake, u64 quantum_us);
#endif
