/* SPDX-License-Identifier: GPL-2.0-or-later */
#ifndef _ASM_SETU_ACENV_H
#define _ASM_SETU_ACENV_H
/* Kernel clients consume public ACPICA types only. The boot-owned interpreter
 * has its own environment; no cache/global-lock/interpreter operations are
 * supplied or silently emulated by this client architecture boundary. */
#include <setu/acpi_client.h>
/* Generic ACPICA defaults would claim a global-lock acquisition or silently
 * omit a cache flush. Those interpreter operations are not client services. */
void setu_linux_acpi_interpreter_operation(void)
    __attribute__((error("ACPICA interpreter operations require the boot-owned Session")));
#define ACPI_ACQUIRE_GLOBAL_LOCK(pointer, acquired) \
    do { setu_linux_acpi_interpreter_operation(); } while (0)
#define ACPI_RELEASE_GLOBAL_LOCK(pointer, pending) \
    do { setu_linux_acpi_interpreter_operation(); } while (0)
#define ACPI_FLUSH_CPU_CACHE() setu_linux_acpi_interpreter_operation()
#endif
