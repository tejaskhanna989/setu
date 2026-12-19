/* SPDX-License-Identifier: GPL-2.0-or-later */
#include "image_resource.h"

static enum setu_amd_image_status
prepare_linear(const struct radeon_info *info, struct ac_addrlib *addrlib,
                const struct setu_amd_linear_image *image,
                struct setu_amd_image_layout_state *layout)
{
   if (!image)
      return setu_amd_prepare_image_layout(info, addrlib, NULL, layout);
   const struct setu_amd_image_description description = {
      .width = image->width, .height = image->height, .levels = 1, .layers = 1,
      .format = image->format, .kind = SETU_AMD_IMAGE_2D, .tiling = SETU_AMD_IMAGE_LINEAR,
   };
   return setu_amd_prepare_image_layout(info, addrlib, &description, layout);
}

enum setu_amd_image_status
setu_amd_query_linear_image_layout(const struct radeon_info *info, struct ac_addrlib *addrlib,
                                   const struct setu_amd_linear_image *image,
                                   struct setu_amd_image_layout *layout)
{
   if (!layout)
      return SETU_AMD_IMAGE_INVALID;
   struct setu_amd_image_layout_state prepared;
   const enum setu_amd_image_status status = prepare_linear(info, addrlib, image, &prepared);
   if (status == SETU_AMD_IMAGE_OK)
      *layout = prepared.storage;
   return status;
}

enum setu_amd_image_status
setu_amd_build_linear_image(const struct radeon_info *info, struct ac_addrlib *addrlib,
                             const struct setu_amd_linear_image *image,
                             const struct setu_amd_buffer_view *view,
                             uint32_t descriptor[8], struct setu_amd_image_layout *layout)
{
   if (!view || !descriptor)
      return SETU_AMD_IMAGE_INVALID;
   struct setu_amd_image_layout_state prepared;
   enum setu_amd_image_status status = prepare_linear(info, addrlib, image, &prepared);
   if (status != SETU_AMD_IMAGE_OK)
      return status;
   struct setu_amd_image_resource resource;
   status = setu_amd_bind_image_resource(&prepared, view, &resource);
   if (status != SETU_AMD_IMAGE_OK)
      return status;
   const struct setu_amd_image_view image_view = {.level_count = 1, .layer_count = 1, .kind = SETU_AMD_IMAGE_2D};
   status = setu_amd_build_image_view(info, &resource, view, &image_view, descriptor);
   if (status == SETU_AMD_IMAGE_OK && layout)
      *layout = prepared.storage;
   return status;
}
