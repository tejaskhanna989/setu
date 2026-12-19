/* SPDX-License-Identifier: GPL-2.0-or-later */
/* The NIR options lavapipe builds a device's shaders with, for the AIR
 * compiler, which reaches lavapipe by no route Vulkan offers. Lavapipe
 * keeps one set per stage up to the callable stage; a stage past its table
 * has none. */
#include "lvp_private.h"

const struct nir_shader_compiler_options *setu_lvp_nir_options(VkPhysicalDevice physical,
                                                            unsigned stage)
{
	VK_FROM_HANDLE(lvp_physical_device, pdevice, physical);
	if (stage >= LVP_SHADER_STAGES)
		return NULL;
	return pdevice->drv_options[stage];
}
