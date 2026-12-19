/*
 * Indirect command buffers. CPU encoding collects in a stream of `EncodeIndirect`
 * entries, each naming its command, which the service takes at the next commit
 * or reset: a loop of setters then crosses the gate once.
 */
#include "Bundle.h"

@interface SetuGPUIndirectCommandBuffer ()
- (void)encode:(uint64_t)command code:(uint32_t)code record:(const void *)record bytes:(size_t)bytes;
@end

#define ENCODE(entry, value) [_buffer encode:_index code:entry record:&(value) bytes:sizeof(value)]
#define SIGNAL(entry) [_buffer encode:_index code:entry record:NULL bytes:0]

@implementation SetuGPUIndirectRenderCommand

- (void)setRenderPipelineState:(SetuGPURenderPipeline *)pipeline
{
	SetuSetPipeline record = {.pipeline = pipeline->_handle};
	ENCODE(SetuIndirectRenderCodeSetPipeline, record);
}

- (void)setBuffer:(SetuGPUBuffer *)buffer stage:(uint64_t)stage offset:(NSUInteger)offset index:(NSUInteger)index
{
	SetuStageBuffer record = {.stage = stage, .buffer = buffer->_handle, .offset = offset, .index = index};
	ENCODE(SetuIndirectRenderCodeSetBuffer, record);
}

- (void)setVertexBuffer:(id)buffer offset:(NSUInteger)offset atIndex:(NSUInteger)index
{
	[self setBuffer:buffer stage:MTLRenderStageVertex offset:offset index:index];
}

- (void)setFragmentBuffer:(id)buffer offset:(NSUInteger)offset atIndex:(NSUInteger)index
{
	[self setBuffer:buffer stage:MTLRenderStageFragment offset:offset index:index];
}

- (void)setObjectBuffer:(id)buffer offset:(NSUInteger)offset atIndex:(NSUInteger)index
{
	[self setBuffer:buffer stage:MTLRenderStageObject offset:offset index:index];
}

- (void)setMeshBuffer:(id)buffer offset:(NSUInteger)offset atIndex:(NSUInteger)index
{
	[self setBuffer:buffer stage:MTLRenderStageMesh offset:offset index:index];
}

- (void)setVertexBuffer:(SetuGPUBuffer *)buffer
		 offset:(NSUInteger)offset
	attributeStride:(NSUInteger)stride
		atIndex:(NSUInteger)index
{
	SetuVertexBufferStride record = {
		.buffer = buffer->_handle,
		.offset = offset,
		.stride = stride,
		.index = index,
	};
	ENCODE(SetuIndirectRenderCodeSetVertexBufferStride, record);
}

- (void)setCullMode:(NSUInteger)mode
{
	SetuMode record = {.mode = mode};
	ENCODE(SetuIndirectRenderCodeSetCullMode, record);
}

- (void)setFrontFacingWinding:(NSUInteger)winding
{
	SetuMode record = {.mode = winding};
	ENCODE(SetuIndirectRenderCodeSetFrontFacingWinding, record);
}

- (void)setTriangleFillMode:(NSUInteger)mode
{
	SetuMode record = {.mode = mode};
	ENCODE(SetuIndirectRenderCodeSetTriangleFillMode, record);
}

- (void)setDepthClipMode:(NSUInteger)mode
{
	SetuMode record = {.mode = mode};
	ENCODE(SetuIndirectRenderCodeSetDepthClipMode, record);
}

- (void)setDepthBias:(float)bias slopeScale:(float)scale clamp:(float)clamp
{
	SetuDepthBias record = {.constant = bias, .slope = scale, .clamp = clamp};
	ENCODE(SetuIndirectRenderCodeSetDepthBias, record);
}

- (void)setDepthStencilState:(SetuGPUDepthStencil *)state
{
	SetuDepthStencilRecord record;
	if (state) {
		record = state->_record;
	} else {
		setu_depth_stencil_record(nil, &record);
	}
	ENCODE(SetuIndirectRenderCodeSetDepthStencilState, record);
}

- (void)setBarrier
{
	SIGNAL(SetuIndirectRenderCodeSetBarrier);
}

- (void)clearBarrier
{
	SIGNAL(SetuIndirectRenderCodeClearBarrier);
}

- (void)reset
{
	SIGNAL(SetuIndirectRenderCodeReset);
}

- (void)drawPrimitives:(NSUInteger)primitive
	   vertexStart:(NSUInteger)start
	   vertexCount:(NSUInteger)count
	 instanceCount:(NSUInteger)instances
	  baseInstance:(NSUInteger)base
{
	SetuDrawPrimitives record = {
		.primitive = primitive,
		.vertex_start = start,
		.vertex_count = count,
		.instance_count = instances,
		.base_instance = base,
	};
	ENCODE(SetuIndirectRenderCodeDrawPrimitives, record);
}

- (void)drawIndexedPrimitives:(NSUInteger)primitive
		   indexCount:(NSUInteger)count
		    indexType:(NSUInteger)type
		  indexBuffer:(SetuGPUBuffer *)indices
	    indexBufferOffset:(NSUInteger)offset
		instanceCount:(NSUInteger)instances
		   baseVertex:(NSInteger)vertex
		 baseInstance:(NSUInteger)base
{
	SetuDrawIndexed record = {
		.primitive = primitive,
		.index_count = count,
		.index_type = type,
		.index_buffer = indices->_handle,
		.index_buffer_offset = offset,
		.instance_count = instances,
		.base_vertex = vertex,
		.base_instance = base,
	};
	ENCODE(SetuIndirectRenderCodeDrawIndexed, record);
}

- (void)patches:(SetuPatchSourceRecord)source
	      start:(NSUInteger)start
	      count:(NSUInteger)count
	  instances:(NSUInteger)instances
	       base:(NSUInteger)base
	    factors:(SetuGPUBuffer *)factors
       factorOffset:(NSUInteger)offset
       factorStride:(NSUInteger)stride
{
	SetuIndirectPatches record = {
		.draw = {
			.source = source,
			.patch_start = start,
			.patch_count = count,
			.instance_count = instances,
			.base_instance = base,
		},
		.factors = {.buffer = factors->_handle, .offset = offset, .instance_stride = stride},
	};
	ENCODE(SetuIndirectRenderCodeDrawPatches, record);
}

- (void)drawPatches:(NSUInteger)points
				  patchStart:(NSUInteger)start
				  patchCount:(NSUInteger)count
			    patchIndexBuffer:(SetuGPUBuffer *)patches
		      patchIndexBufferOffset:(NSUInteger)patchOffset
			       instanceCount:(NSUInteger)instances
				baseInstance:(NSUInteger)base
		    tessellationFactorBuffer:(id)factors
	      tessellationFactorBufferOffset:(NSUInteger)factorOffset
	tessellationFactorBufferInstanceStride:(NSUInteger)stride
{
	SetuPatchSourceRecord source = {
		.control_points = points,
		.patch_index_buffer = patches ? patches->_handle : 0,
		.patch_index_offset = patchOffset,
	};
	[self patches:source
		       start:start
		       count:count
		   instances:instances
			base:base
		     factors:factors
		factorOffset:factorOffset
		factorStride:stride];
}

- (void)drawIndexedPatches:(NSUInteger)points
				  patchStart:(NSUInteger)start
				  patchCount:(NSUInteger)count
			    patchIndexBuffer:(SetuGPUBuffer *)patches
		      patchIndexBufferOffset:(NSUInteger)patchOffset
		     controlPointIndexBuffer:(SetuGPUBuffer *)controls
	       controlPointIndexBufferOffset:(NSUInteger)controlOffset
			       instanceCount:(NSUInteger)instances
				baseInstance:(NSUInteger)base
		    tessellationFactorBuffer:(id)factors
	      tessellationFactorBufferOffset:(NSUInteger)factorOffset
	tessellationFactorBufferInstanceStride:(NSUInteger)stride
{
	SetuPatchSourceRecord source = {
		.control_points = points,
		.patch_index_buffer = patches ? patches->_handle : 0,
		.patch_index_offset = patchOffset,
		.control_point_index_buffer = controls->_handle,
		.control_point_index_offset = controlOffset,
	};
	[self patches:source
		       start:start
		       count:count
		   instances:instances
			base:base
		     factors:factors
		factorOffset:factorOffset
		factorStride:stride];
}

- (void)setObjectThreadgroupMemoryLength:(NSUInteger)length atIndex:(NSUInteger)index
{
	SetuSetThreadgroupMemory record = {.length = length, .index = index};
	ENCODE(SetuIndirectRenderCodeSetObjectThreadgroupMemory, record);
}

- (void)drawMeshThreadgroups:(MTLSize)groups
    threadsPerObjectThreadgroup:(MTLSize)object
      threadsPerMeshThreadgroup:(MTLSize)mesh
{
	SetuDrawMesh record = {
		.size = {groups.width, groups.height, groups.depth},
		.object_threads = {object.width, object.height, object.depth},
		.mesh_threads = {mesh.width, mesh.height, mesh.depth},
	};
	ENCODE(SetuIndirectRenderCodeDrawMeshThreadgroups, record);
}

- (void)drawMeshThreads:(MTLSize)threads
    threadsPerObjectThreadgroup:(MTLSize)object
      threadsPerMeshThreadgroup:(MTLSize)mesh
{
	SetuDrawMesh record = {
		.size = {threads.width, threads.height, threads.depth},
		.object_threads = {object.width, object.height, object.depth},
		.mesh_threads = {mesh.width, mesh.height, mesh.depth},
	};
	ENCODE(SetuIndirectRenderCodeDrawMeshThreads, record);
}

@end

@implementation SetuGPUIndirectComputeCommand

- (void)setComputePipelineState:(SetuGPUComputePipeline *)pipeline
{
	SetuSetPipeline record = {.pipeline = pipeline->_handle};
	ENCODE(SetuIndirectComputeCodeSetPipeline, record);
}

- (void)setKernelBuffer:(SetuGPUBuffer *)buffer offset:(NSUInteger)offset atIndex:(NSUInteger)index
{
	SetuSetBuffer record = {.buffer = buffer->_handle, .offset = offset, .index = index};
	ENCODE(SetuIndirectComputeCodeSetBuffer, record);
}

- (void)setKernelBuffer:(SetuGPUBuffer *)buffer
		 offset:(NSUInteger)offset
	attributeStride:(NSUInteger)stride
		atIndex:(NSUInteger)index
{
	SetuVertexBufferStride record = {
		.buffer = buffer->_handle,
		.offset = offset,
		.stride = stride,
		.index = index,
	};
	ENCODE(SetuIndirectComputeCodeSetBufferStride, record);
}

- (void)setThreadgroupMemoryLength:(NSUInteger)length atIndex:(NSUInteger)index
{
	SetuSetThreadgroupMemory record = {.length = length, .index = index};
	ENCODE(SetuIndirectComputeCodeSetThreadgroupMemory, record);
}

- (void)setImageblockWidth:(NSUInteger)width height:(NSUInteger)height
{
	SetuImageblockSize record = {.width = width, .height = height};
	ENCODE(SetuIndirectComputeCodeSetImageblockSize, record);
}

- (void)setStageInRegion:(MTLRegion)region
{
	SetuStageInRegion record = {
		.origin = {region.origin.x, region.origin.y, region.origin.z},
		.size = {region.size.width, region.size.height, region.size.depth},
	};
	ENCODE(SetuIndirectComputeCodeSetStageInRegion, record);
}

- (void)setBarrier
{
	SIGNAL(SetuIndirectComputeCodeSetBarrier);
}

- (void)clearBarrier
{
	SIGNAL(SetuIndirectComputeCodeClearBarrier);
}

- (void)reset
{
	SIGNAL(SetuIndirectComputeCodeReset);
}

- (void)concurrentDispatchThreadgroups:(MTLSize)groups threadsPerThreadgroup:(MTLSize)threads
{
	SetuDispatch record = {
		.size = {groups.width, groups.height, groups.depth},
		.threads = {threads.width, threads.height, threads.depth},
	};
	ENCODE(SetuIndirectComputeCodeDispatchThreadgroups, record);
}

- (void)concurrentDispatchThreads:(MTLSize)size threadsPerThreadgroup:(MTLSize)threads
{
	SetuDispatch record = {
		.size = {size.width, size.height, size.depth},
		.threads = {threads.width, threads.height, threads.depth},
	};
	ENCODE(SetuIndirectComputeCodeDispatchThreads, record);
}

@end

@implementation SetuGPUIndirectCommandBuffer {
	SetuStream _encoding;
	os_unfair_lock _lock;
	/* Held while the buffer's address is first asked for. */
	os_unfair_lock _residence;
}

- (void)dealloc
{
	[_device forgetIndirect:self];
	setu_stream_free(&_encoding);
}

- (NSUInteger)size
{
	return _size;
}

/* Handing out the buffer's address makes it GPU-resident, its commands
 * records shaders may write, so a buffer holds records only once asked for
 * it: one only the CPU encodes keeps every command it may hold, such as
 * patch draws, which records cannot express. */
- (MTLResourceID)gpuResourceID
{
	os_unfair_lock_lock(&_residence);
	if (!_resourceID) {
		[self flush];
		SetuHandle identified = {.handle = _handle};
		SetuValue resource = {};
		SetuFailure failure;
		if (SETU_CALL(&_device->_gate, IndirectResourceId, &identified, &resource, &failure) != SetuStatusOk) {
			setu_report("an indirect command buffer's resource ID", &failure);
		}
		_resourceID = resource.value;
	}
	uint64_t resource = _resourceID;
	os_unfair_lock_unlock(&_residence);
	return (MTLResourceID){resource};
}

- (id)indirectRenderCommandAtIndex:(NSUInteger)index
{
	SetuGPUIndirectRenderCommand *command = [SetuGPUIndirectRenderCommand new];
	command->_buffer = self;
	command->_index = index;
	return command;
}

- (id)indirectComputeCommandAtIndex:(NSUInteger)index
{
	SetuGPUIndirectComputeCommand *command = [SetuGPUIndirectComputeCommand new];
	command->_buffer = self;
	command->_index = index;
	return command;
}

- (void)encode:(uint64_t)command code:(uint32_t)code record:(const void *)record bytes:(size_t)bytes
{
	SetuIndirectTarget target = {.command = command};
	os_unfair_lock_lock(&_lock);
	bool first = _encoding.length == 0;
	setu_stream_entry(&_encoding, code, &target, sizeof(target), record, bytes);
	os_unfair_lock_unlock(&_lock);
	if (first) {
		[_device noteIndirect:self];
	}
}

- (void)flush
{
	os_unfair_lock_lock(&_lock);
	if (_encoding.length) {
		SetuEncodeIndirectRequest request = {
			.buffer = _handle,
			.commands = setu_span(_encoding.bytes, _encoding.length),
		};
		SetuEmpty nothing;
		SetuFailure failure;
		SetuSpans spans = {.reads = &request.commands, .read_count = 1};
		if (SETU_CALL_SPANS(&_device->_gate, EncodeIndirect, &request, &nothing, spans, &failure)
		    != SetuStatusOk) {
			setu_report("encoding an indirect command", &failure);
		}
		_encoding.length = 0;
	}
	os_unfair_lock_unlock(&_lock);
}

- (void)resetWithRange:(NSRange)range
{
	[self flush];
	SetuIndirectRange request = {.buffer = _handle, .first = range.location, .count = range.length};
	SetuEmpty nothing;
	SetuFailure failure;
	if (SETU_CALL(&_device->_gate, ResetIndirect, &request, &nothing, &failure) != SetuStatusOk) {
		setu_report("resetWithRange:", &failure);
	}
}

@end

@implementation SetuGPUDevice (Indirect)

- (id)newIndirectCommandBufferWithDescriptor:(id)descriptor maxCount:(NSUInteger)count options:(NSUInteger)options
{
	return [self newIndirectCommandBufferWithDescriptor:descriptor maxCommandCount:count options:options];
}

- (id)newIndirectCommandBufferWithDescriptor:(id)descriptor
			     maxCommandCount:(NSUInteger)count
				     options:(NSUInteger)options
{
	uint64_t inherits = ([descriptor inheritPipelineState] ? SetuIndirectInherits_PIPELINE_STATE : 0)
			    | ([descriptor inheritBuffers] ? SetuIndirectInherits_BUFFERS : 0)
			    | ([descriptor inheritCullMode] ? SetuIndirectInherits_CULL_MODE : 0)
			    | ([descriptor inheritDepthStencilState] ? SetuIndirectInherits_DEPTH_STENCIL_STATE : 0)
			    | ([descriptor inheritDepthBias] ? SetuIndirectInherits_DEPTH_BIAS : 0)
			    | ([descriptor inheritDepthClipMode] ? SetuIndirectInherits_DEPTH_CLIP_MODE : 0)
			    | ([descriptor inheritFrontFacingWinding] ? SetuIndirectInherits_FRONT_FACING_WINDING : 0)
			    | ([descriptor inheritTriangleFillMode] ? SetuIndirectInherits_TRIANGLE_FILL_MODE : 0);
	SetuNewIndirectRequest request = {
		.command_types = [descriptor commandTypes],
		.inherits = inherits,
		.max_command_count = count,
		.max_vertex_buffer_bind_count = [descriptor maxVertexBufferBindCount],
		.max_fragment_buffer_bind_count = [descriptor maxFragmentBufferBindCount],
		.max_kernel_buffer_bind_count = [descriptor maxKernelBufferBindCount],
		.max_kernel_threadgroup_memory_bind_count = [descriptor maxKernelThreadgroupMemoryBindCount],
		.max_object_buffer_bind_count = [descriptor maxObjectBufferBindCount],
		.max_mesh_buffer_bind_count = [descriptor maxMeshBufferBindCount],
		.support_ray_tracing = [descriptor supportRayTracing],
		.support_dynamic_attribute_stride = [descriptor supportDynamicAttributeStride],
	};
	SetuHandle response;
	SetuFailure failure;
	if (SETU_CALL(&_gate, NewIndirectCommandBuffer, &request, &response, &failure) != SetuStatusOk) {
		setu_report("an indirect command buffer", &failure);
		return nil;
	}
	SetuGPUIndirectCommandBuffer *buffer = [[SetuGPUIndirectCommandBuffer alloc] initWithDevice:self
											       handle:response.handle];
	buffer->_options = options;
	buffer->_size = count;
	return buffer;
}

@end
