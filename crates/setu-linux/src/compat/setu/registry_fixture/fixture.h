/* SPDX-License-Identifier: GPL-2.0-or-later */
#ifndef SETU_REGISTRY_FIXTURE_H
#define SETU_REGISTRY_FIXTURE_H
#include <linux/module.h>
#include <setu/registry.h>
/* Authored controlled fixture effects; never substitutes for driver services. */
void setu_registry_fixture_event(unsigned int value);
extern const struct setu_linux_registry_image setu_linux_fixture_image;
const struct kernel_param *setu_fixture_first_count(void);
const struct kernel_param *setu_fixture_first_borrowed(void);
const struct kernel_param *setu_fixture_second_count(void);
const struct kernel_param *setu_fixture_third_count(void);
#endif
