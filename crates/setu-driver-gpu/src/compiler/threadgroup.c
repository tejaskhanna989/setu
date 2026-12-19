/* SPDX-License-Identifier: GPL-2.0-or-later */
#include "threadgroup.h"
#include <string.h>

static bool request_valid(const struct setu_metal_threadgroup_request *request)
{
    if (!request) return true;
    if (request->size != sizeof(*request) || request->abi != SETU_METAL_THREADGROUP_ABI ||
        request->reserved || request->count > AIR_MAX_ARGUMENTS || (request->count && !request->rows)) return false;
    for (unsigned i = 0; i < request->count; i++) {
        if (request->rows[i].reserved) return false;
        for (unsigned j = 0; j < i; j++)
            if (request->rows[j].index == request->rows[i].index) return false;
    }
    return true;
}
static const struct setu_metal_threadgroup_request_row *find(
    const struct setu_metal_threadgroup_request *request, unsigned index)
{
    if (request) {
        for (unsigned i = 0; i < request->count; i++)
            if (request->rows[i].index == index) return &request->rows[i];
    }
    return NULL;
}
enum setu_metal_threadgroup_status setu_metal_threadgroup_normalize(
    const struct setu_air_argument_info *arguments, uint32_t argument_count,
    const struct setu_metal_threadgroup_request *request, uint32_t max_bytes,
    struct setu_metal_threadgroup_specialization *output)
{
    if (!output || argument_count > AIR_MAX_ARGUMENTS || (argument_count && !arguments) || !request_valid(request))
        return SETU_METAL_THREADGROUP_INVALID;
    struct setu_metal_threadgroup_specialization result = {0};
    uint64_t total = 0;
    for (unsigned i = 0; i < argument_count; i++) {
        const struct setu_air_argument_info *arg = &arguments[i];
        if (arg->kind != 1 || arg->buffer.address_space != 3) continue;
        const struct setu_air_buffer *b = &arg->buffer;
        if (!arg->plain_buffer_type || !b->type_size || !b->type_alignment ||
            (b->type_alignment & (b->type_alignment - 1)) || b->access < SETU_AIR_READ || b->access > SETU_AIR_READ_WRITE)
            return SETU_METAL_THREADGROUP_UNSUPPORTED;
        for (unsigned j = 0; j < result.count; j++)
            if (result.bindings[j].buffer.index == b->index || result.bindings[j].buffer.argument == b->argument)
                return SETU_METAL_THREADGROUP_INVALID;
        const struct setu_metal_threadgroup_request_row *row = find(request, b->index);
        if (!row || !row->bytes || row->bytes < b->type_size || row->bytes % SETU_METAL_THREADGROUP_ALIGNMENT)
            return SETU_METAL_THREADGROUP_UNSUPPORTED;
        unsigned alignment = b->type_alignment < SETU_METAL_THREADGROUP_ALIGNMENT ?
            SETU_METAL_THREADGROUP_ALIGNMENT : b->type_alignment;
        if (!max_bytes || row->bytes > max_bytes || total > max_bytes - row->bytes || alignment > max_bytes)
            return SETU_METAL_THREADGROUP_LIMIT;
        total += row->bytes;
        result.bindings[result.count++] = (struct setu_metal_threadgroup_binding) {
            .buffer = *b, .bytes = row->bytes, .alignment = alignment,
        };
    }
    if (request && result.count != request->count) return SETU_METAL_THREADGROUP_INVALID;
    *output = result;
    return SETU_METAL_THREADGROUP_OK;
}
bool setu_metal_threadgroup_matches(const struct setu_metal_threadgroup_specialization *compiled,
                                    const struct setu_metal_threadgroup_request *request)
{
    if (!compiled || compiled->count > AIR_MAX_ARGUMENTS || !request_valid(request) ||
        compiled->count != (request ? request->count : 0)) return false;
    for (unsigned i = 0; i < compiled->count; i++) {
        const struct setu_metal_threadgroup_request_row *row = find(request, compiled->bindings[i].buffer.index);
        if (!row || row->bytes != compiled->bindings[i].bytes) return false;
    }
    return true;
}
