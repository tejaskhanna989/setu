/* SPDX-License-Identifier: GPL-2.0-or-later */
#ifndef SETU_METAL_COMPILER_H
#define SETU_METAL_COMPILER_H
/* The Metal device's compiler service: shader::Compiler's reflection and
 * compilation of one AIR function, over the binding ABI of metal_abi.h. The
 * platform links it with LLVM and Mesa and hands the device a table of these
 * functions; metal/compiler.rs mirrors every layout here, and the
 * SETU_METAL_*_BYTES sizes are checked on both sides. */
#include "metal_abi.h"

/* MTLFunctionType values of the stages. */
enum setu_metal_function_stage {
   SETU_METAL_VERTEX = 1,
   SETU_METAL_FRAGMENT = 2,
   SETU_METAL_KERNEL = 3,
   SETU_METAL_VISIBLE = 5,
   SETU_METAL_MESH = 7,
   SETU_METAL_OBJECT = 8,
};

#define SETU_METAL_ATTRIBUTES 31u
#define SETU_METAL_VARYINGS 32u
/* Eight render targets and the second source of dual-source blending. */
#define SETU_METAL_COLOR_OUTPUTS 9u
#define SETU_METAL_FUNCTION_CONSTANTS 256u
#define SETU_METAL_NAME_BYTES 8192u

/* Access flags, as shader.rs Access. */
#define SETU_METAL_ACCESS_READ 1u
#define SETU_METAL_ACCESS_WRITE 2u
#define SETU_METAL_ACCESS_SAMPLE 4u

/* A buffer slot; argument_buffer marks an argument buffer. */
struct setu_metal_buffer_use {
   uint32_t index, access, argument_buffer;
};
/* A texture slot: type is an enum setu_air_texture_type and primitive the
 * enum setu_air_primitive of its components. */
struct setu_metal_texture_use {
   uint32_t index, access, type, primitive;
};
/* A threadgroup buffer slot and the bytes its type declares. */
struct setu_metal_threadgroup_use {
   uint32_t index, bytes;
};
/* A stage-in attribute the function declares; of a post-tessellation
 * vertex function, a control point's or else its patch's. active marks one
 * the function reads, which alone needs a layout; its name is in names. */
struct setu_metal_attribute_use {
   uint32_t index, primitive, components, patch_control_point, active, name, name_bytes;
};
/* A varying: its identifier is names[identifier, identifier + bytes). */
struct setu_metal_varying {
   uint32_t identifier, identifier_bytes, primitive, components, per_primitive;
};
/* A render target output; dual_source marks [[index(1)]]. */
struct setu_metal_color_output {
   uint32_t index, primitive, dual_source;
};

/* A function constant: its name and MSL type spelling are in names. */
struct setu_metal_function_constant {
   uint32_t index, name, name_bytes, type, type_bytes, required;
};

/* One function's reflection; a visible function's holds only its stage and
 * the module's facts. names holds the attribute names, the varying
 * identifiers, the function constants' names and types and the module's
 * llvm.ident, whose bytes are zero when it records none. */
struct setu_metal_reflection {
   uint32_t stage, max_total_threads;
   uint64_t threadgroup_bytes;
   uint32_t buffer_count, texture_count, sampler_count, threadgroup_count;
   uint32_t attribute_count, varying_count, color_output_count;
   uint32_t writes_depth, writes_stencil, writes_sample_mask, discards, amplification;
   uint32_t ident, ident_bytes, names_bytes, function_constant_count;
   /* A post-tessellation vertex function's enum setu_air_patch and the
    * control points it declares, zero when it declares none. */
   uint32_t patch, patch_control_points;
   /* Whether a fragment function reads its barycentric coordinates, and
    * interpolates an interpolant, and whether a function takes a visible
    * function table. */
   uint32_t barycentrics, interpolants, function_tables;
   /* Whether the function's module encodes indirect commands, and may set
    * or copy their barriers. */
   uint32_t commands, command_barriers;
   /* The color attachments a fragment function reads, one bit each. */
   uint32_t attachment_reads;
   /* The bytes of each element of a kernel's explicit imageblock, or zero
    * for a function without one. */
   uint32_t imageblock_bytes;
   struct setu_metal_buffer_use buffers[SETU_METAL_BUFFERS];
   struct setu_metal_texture_use textures[SETU_METAL_TEXTURES];
   uint32_t samplers[SETU_METAL_SAMPLERS];
   struct setu_metal_threadgroup_use threadgroup[SETU_METAL_BUFFERS];
   struct setu_metal_attribute_use attributes[SETU_METAL_ATTRIBUTES];
   struct setu_metal_varying varyings[SETU_METAL_VARYINGS];
   struct setu_metal_color_output color_outputs[SETU_METAL_COLOR_OUTPUTS];
   struct setu_metal_function_constant function_constants[SETU_METAL_FUNCTION_CONSTANTS];
   char names[SETU_METAL_NAME_BYTES];
};
#define SETU_METAL_REFLECTION_BYTES 18800u

/* The stages the device's shaders take, which index setu_metal_target::nir
 * by Mesa's mesa_shader_stage: vertex through mesh. */
#define SETU_METAL_NIR_STAGES 8u
/* Every stage's options the same, for a driver with one set for all. */
#define SETU_METAL_NIR_ALL(options) \
   {(options), (options), (options), (options), (options), (options), (options), (options)}

/* The target's facts, fixed for a device. nir is the Vulkan driver's
 * compiler options for each stage, which must outlive every shader compiled
 * with them: a driver builds a stage's shaders with that stage's. */
struct setu_metal_target {
   const nir_shader_compiler_options *nir[SETU_METAL_NIR_STAGES];
   uint32_t max_instructions, max_threadgroup_bytes, max_private_bytes, max_constant_bytes;
   uint32_t max_varying_slots, max_payload_bytes, max_mesh_vertices, max_mesh_primitives;
   /* Nonzero when fragment shaders may write the stencil reference. */
   uint32_t stencil_export;
   /* Nonzero when fragment shaders may use raster order groups. */
   uint32_t raster_order_groups;
   /* Nonzero when a fragment function writing the stencil reference without
    * stencil export runs the fragment tests itself. */
   uint32_t fragment_tests;
   /* The memory whose 32-bit float atomic add the device lacks
    * (SETU_METAL_FLOAT_ADD_*): each such add of a function is a
    * compare-and-swap loop instead, as Vulkan's integer atomics allow. */
   uint32_t float_add_by_swap;
};
#define SETU_METAL_TARGET_BYTES 112u
#define SETU_METAL_FLOAT_ADD_DEVICE 1u
#define SETU_METAL_FLOAT_ADD_THREADGROUP 2u

/* A threadgroup buffer's setThreadgroupMemoryLength:atIndex:. */
struct setu_metal_threadgroup_length {
   uint32_t index, bytes;
};
/* A linked varying, at the location of its position. */
struct setu_metal_linked_varying {
   const char *identifier;
   size_t identifier_bytes;
   uint32_t per_primitive;
};
#define SETU_METAL_LINKED_VARYING_BYTES 24u

#define SETU_METAL_CONSTANT_VALUE_BYTES 24u

/* A color attachment a fragment function reads and writes as storage
 * (setu_air_attachment_access): the VkFormat realizing its pixel format,
 * zero for one the blend unit writes, and its texel bytes; then its
 * MTLRenderPipelineColorAttachmentDescriptor's blending: whether it blends,
 * its MTLColorWriteMask, its MTLBlendOperations of color and alpha, and its
 * MTLBlendFactors of source and destination color and alpha. */
struct setu_metal_attachment {
   uint32_t format, bytes;
   uint8_t blend, write_mask, rgb_op, alpha_op;
   uint8_t source_rgb, destination_rgb, source_alpha, destination_alpha;
   /* A two-plane format's planes (enum setu_air_planes), zero for one. */
   uint8_t planes;
};

/* shader.rs Specialization, with a post-tessellation vertex function's
 * pipeline tessellation, and the stage-in layout a kernel or
 * post-tessellation vertex function fetches by; either may be NULL, and
 * every other function has neither. The modules are those of the
 * pipeline's linked functions and preloaded dynamic libraries, which the
 * function's module does not hold, and handle i + 1 of a visible function
 * table calls linked_functions[i] (air_to_nir.h). */
struct setu_metal_specialization {
   uint32_t workgroup_size[3];
   uint32_t threadgroup_length_count;
   const struct setu_metal_threadgroup_length *threadgroup_lengths;
   const struct setu_metal_linked_varying *varyings;
   uint32_t varying_count, amplified, launched_by_grid;
   /* A kernel of indirect commands: its dispatches' DispatchArguments shape
    * its threadgroups, of at most workgroup_size[0] threads, and place its
    * threadgroup buffers. */
   uint32_t dynamic_threadgroups;
   uint32_t constant_count;
   const struct setu_air_constant_value *constants;
   const struct setu_metal_tessellation *tessellation;
   const struct setu_metal_stage_in *stage_in;
   const struct setu_air_module *modules;
   const struct setu_air_linked_function *linked_functions;
   uint32_t module_count, linked_function_count;
   /* The stage's maxCallStackDepth, to which recursion through visible
    * function tables unrolls. */
   uint32_t max_call_stack_depth;
   /* The sampler of each constexpr sampler state of the function's and the
    * linked modules (setu_metal_sampler_states). */
   uint32_t sampler_count;
   const struct setu_air_constexpr_sampler *samplers;
   /* A fragment function's color attachments, attachment_count of them,
    * and its pipeline's samples per pixel. */
   const struct setu_metal_attachment *attachments;
   uint32_t attachment_count, samples;
   /* Narrowing floating-point conversions round toward zero, as the
    * library's MTLCompileOptions ask, not to nearest even. Then a fragment
    * function's extended-range color attachments, three bits each by location
    * (air_to_nir.h enum setu_air_extended_range). */
   uint32_t round_toward_zero, extended_range;
   /* A vertex function's MTLVertexFormat of each input, by location, that
    * its pipeline fetches as 32-bit words, the device's vertex input
    * lacking the format; zero for the rest. */
   uint8_t vertex_formats[32];
   /* A kernel's explicit imageblock's width and height, its encoder's
    * setImageblockWidth:height:, or zero for its threadgroup's. */
   uint32_t imageblock_size[2];
   /* A tile function of dynamic threadgroups: its pass's color attachments
    * are attachments' formats, which its implicit imageblock accesses, and
    * samples its samples per pixel. */
   uint32_t tile;
   /* A fragment function's fragment tests: SETU_METAL_SELF_TESTS when it
    * runs them itself, accessing storage attachments its pipeline cannot
    * test fragments for first, and its pipeline's alpha to coverage and
    * alpha to one (setu_air_stage_options::self_tests). */
   uint32_t fragment_tests;
   /* Metal's bicubic filter and pixel coordinates, which shaders apply:
    * bit n when the sampler bound at index n has either at the draws or
    * dispatches this compilation serves, and SETU_METAL_BICUBIC_IDS when
    * the function's process has made such samplers, which its samplers of
    * argument values may then be. */
   uint32_t bicubic;
};
#define SETU_METAL_BICUBIC_IDS 0x80000000u
#define SETU_METAL_SPECIALIZATION_BYTES 200u
#define SETU_METAL_SELF_TESTS 1u
#define SETU_METAL_ALPHA_TO_COVERAGE 2u
#define SETU_METAL_ALPHA_TO_ONE 4u
#define SETU_METAL_ATTACHMENT_BYTES 20u
#define SETU_METAL_CONSTEXPR_SAMPLER_BYTES 16u
#define SETU_METAL_MODULE_BYTES 48u
#define SETU_METAL_LINKED_FUNCTION_BYTES 16u
/* The metal_abi.h layouts it points to. */
#define SETU_METAL_PIPELINE_TESSELLATION_BYTES 28u
#define SETU_METAL_STAGE_IN_BYTES 752u

/* Reflects entry of the AIR module specialized with the function constant
 * values, without the arguments a false [[function_constant]] makes absent;
 * with NULL values, unspecialized, with every argument it declares. False
 * after reporting why in error. */
bool setu_metal_reflect(const void *air, size_t size, const char *entry,
                         const struct setu_air_constant_value *constants,
                         uint32_t constant_count, struct setu_metal_reflection *reflection,
                         struct setu_air_error *error);

/* MTLBindingType's kinds of binding a function argument is. */
enum setu_metal_binding_kind {
   SETU_METAL_BINDING_BUFFER,
   SETU_METAL_BINDING_THREADGROUP,
   SETU_METAL_BINDING_TEXTURE,
   SETU_METAL_BINDING_SAMPLER,
   SETU_METAL_BINDING_FUNCTION_TABLE,
   SETU_METAL_BINDING_OBJECT_PAYLOAD,
   SETU_METAL_BINDING_IMAGEBLOCK,
};

#define SETU_METAL_BINDINGS 128u
#define SETU_METAL_MEMBERS 1024u
#define SETU_METAL_BINDING_NAME_BYTES 32768u

/* A binding: its kind, index, count of array elements, SETU_METAL_ACCESS
 * flags and whether the function uses it; a buffer's argument_buffer, and
 * the size, alignment and MSL type spelling of what a buffer, threadgroup
 * buffer or payload points to, with its structure's members; a texture's
 * enum setu_air_texture_type, component enum setu_air_primitive and
 * depth. Its name and type are in names. */
struct setu_metal_binding {
   uint32_t kind, index, count, access, used, argument_buffer;
   uint32_t name, name_bytes, type, type_bytes;
   uint32_t size, alignment;
   uint32_t texture_type, primitive, depth;
   uint32_t members, member_count;
};
/* A structure member: its offset, the bytes of one element, its element
 * count (zero for one), its name and MSL type spelling, and the members of
 * the structure it is or, in an argument buffer, points to. An argument
 * buffer's member is an argument holding count resources of an enum
 * setu_air_field_kind from [[id]] id: as a binding of that kind, its
 * access, pointee size and alignment, and texture type, component and
 * depth. */
struct setu_metal_member {
   uint32_t offset, size, elements, count;
   uint32_t name, name_bytes, type, type_bytes;
   uint32_t members, member_count;
   uint32_t argument, kind, id, access, size_pointed, alignment_pointed;
   uint32_t texture_type, primitive, depth;
};
/* A function's bindings, in argument order, and their structures'
 * members, each structure's contiguous. */
struct setu_metal_bindings {
   uint32_t binding_count, member_count, names_bytes;
   struct setu_metal_binding bindings[SETU_METAL_BINDINGS];
   struct setu_metal_member members[SETU_METAL_MEMBERS];
   char names[SETU_METAL_BINDING_NAME_BYTES];
};
#define SETU_METAL_BINDINGS_BYTES 119308u

/* The bindings of entry, specialized as setu_metal_reflect specializes
 * it: MTLPipelineOptionBindingInfo's reflection and the layouts argument
 * encoders write. False after reporting why in error. */
bool setu_metal_reflect_bindings(const void *air, size_t size, const char *entry,
                                  const struct setu_air_constant_value *constants,
                                  uint32_t constant_count, struct setu_metal_bindings *bindings,
                                  struct setu_air_error *error);

/* Calls visit with the name and stage of each function the AIR module lists,
 * for a library of source, whose container has no list. This reads only module
 * metadata. False after reporting why, or when visit refuses one. */
typedef bool (*setu_metal_visit_function)(void *data, const char *name, size_t name_bytes,
                                           enum setu_metal_function_stage stage);
bool setu_metal_functions(const void *air, size_t size, setu_metal_visit_function visit,
                           void *data, struct setu_air_error *error);
/* Calls visit with each function a dynamic library of the module exports,
 * its stage SETU_METAL_KERNEL, which nothing reads. False after
 * reporting why, or when visit refuses one. */
bool setu_metal_exports(const void *air, size_t size, setu_metal_visit_function visit,
                         void *data, struct setu_air_error *error);

/* Calls visit with the AIR of a module of stitched functions, whose calls
 * stay declarations a pipeline links. False after reporting why. */
bool setu_metal_stitch(const struct setu_air_stitch_source *sources, uint32_t source_count,
                        const struct setu_air_stitch_graph *graphs, uint32_t graph_count,
                        setu_air_visit_bytes visit, void *data, struct setu_air_error *error);

#define SETU_METAL_SAMPLER_STATES 256u

/* The constexpr sampler states the AIR module declares, each Apple's
 * encoding, which metal/sampler.rs decodes. This reads only module metadata.
 * False after reporting why. */
bool setu_metal_sampler_states(const void *air, size_t size,
                                uint64_t states[SETU_METAL_SAMPLER_STATES], uint32_t *count,
                                struct setu_air_error *error);

/* Compiles entry against the specialization: NIR whose entry point is
 * main, which setu_metal_release frees, or NULL after reporting why. A
 * visible function compiles only into the functions that link it. */
nir_shader *setu_metal_compile(const void *air, size_t size, const char *entry,
                                const struct setu_metal_target *target,
                                const struct setu_metal_specialization *specialization,
                                struct setu_air_error *error);

/* As setu_metal_compile, with the compiler's own successful reflection of
 * this exact AIR, entry and constant values. This reads only the stage, patch,
 * threadgroup bytes and varying descriptors with their identifiers. The
 * caller owns the reflection through the call. NULL asks it to reflect. */
nir_shader *setu_metal_compile_reflected(const void *air, size_t size, const char *entry,
                                         const struct setu_metal_target *target,
                                         const struct setu_metal_specialization *specialization,
                                         const struct setu_metal_reflection *reflection,
                                         struct setu_air_error *error);

/* The vertex and control stages a tessellated pipeline runs ahead of its
 * post-tessellation vertex function (metal_abi.h), each with entry point
 * main, which setu_metal_release frees. */
void setu_metal_tessellation_stages(const struct setu_metal_target *target,
                                     const struct setu_metal_tessellation *tessellation,
                                     nir_shader *stages[2]);

void setu_metal_release(nir_shader *shader);

/* The NIR nir_serialize wrote of a shader setu_metal_compile made, with its
 * stage's options, which setu_metal_release frees, or NULL when the bytes
 * are not one whole serialized shader of a stage the target has. */
nir_shader *setu_metal_deserialize(const void *data, size_t size,
                                    const struct setu_metal_target *target);

/* The buffer slots a compiled function accesses through its stage's table,
 * one bit each: the arguments it references, which Metal requires bound. */
uint32_t setu_metal_buffer_reads(const nir_shader *shader);
#endif
