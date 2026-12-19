/* SPDX-License-Identifier: GPL-2.0-or-later */
#ifndef SETU_IRQ_H
#define SETU_IRQ_H
#include <linux/types.h>

/* Run the handlers of a raised line, on the owner's service task. */
void setu_linux_irq_run(unsigned int irq);
bool setu_linux_irq_actions_joined(unsigned int irq);
/* Free every request left on the line, as free_irq frees each with its own
 * dev_id, and return how many there were. */
unsigned int setu_linux_irq_free_line(unsigned int irq);
/* Owners number the lines they route below this. Lines a driver maps in an
 * IRQ domain are numbered from it up (arch_dynirq_lower_bound), so the two
 * never meet. */
#define SETU_LINUX_OWNER_LINES 256U
#endif
