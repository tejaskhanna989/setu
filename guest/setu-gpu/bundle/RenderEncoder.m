/* The render encoder and the parallel encoder that hands out its children. */
#include "Bundle.h"

#define ENTRY(code, record) setu_stream_entry(_stream, code, &(record), sizeof(record), NULL, 0)

/* Every stage's bindings, by `MTLRenderStages` bit. */
#define STAGE_BINDINGS(Stage, bit)                                                                 \
	-(void)set##Stage##Buffer : (id)buffer offset : (NSUInteger)offset atIndex                 \
		: (NSUInteger)index                                                                \
	{                                                                                          \
		[self bindBuffer:buffer stage:bit offset:offset index:index];                      \
	}                                                                                          \
	-(void)set##Stage##Buffers : (const id __unsafe_unretained[])buffers offsets               \
		: (const NSUInteger[])offsets withRange : (NSRange)range                           \
	{                                                                                          \
		for (NSUInteger i = 0; i < range.length; i++) {                                    \
			[self bindBuffer:buffers[i]                                                \
				   stage:bit                                                       \
				  offset:offsets[i]                                                \
				   index:range.location + i];                                      \
		}                                                                                  \
	}                                                                                          \
	-(void)set##Stage##BufferOffset : (NSUInteger)offset atIndex : (NSUInteger)index           \
	{                                                                                          \
		SetuStageBufferOffset command = {.stage = bit, .offset = offset, .index = index}; \
		ENTRY(SetuRenderCodeSetBufferOffset, command);                                    \
	}                                                                                          \
	-(void)set##Stage##Bytes : (const void *)bytes length : (NSUInteger)length atIndex         \
		: (NSUInteger)index                                                                \
	{                                                                                          \
		SetuStageBytes command = {.stage = bit, .index = index};                          \
		setu_stream_entry(_stream, SetuRenderCodeSetBytes, &command, sizeof(command),    \
				   bytes, length);                                                 \
	}                                                                                          \
	-(void)set##Stage##Texture : (id)texture atIndex : (NSUInteger)index                       \
	{                                                                                          \
		[self bindTexture:texture stage:bit index:index];                                  \
	}                                                                                          \
	-(void)set##Stage##Textures : (const id __unsafe_unretained[])textures withRange           \
		: (NSRange)range                                                                   \
	{                                                                                          \
		for (NSUInteger i = 0; i < range.length; i++) {                                    \
			[self bindTexture:textures[i] stage:bit index:range.location + i];         \
		}                                                                                  \
	}                                                                                          \
	-(void)set##Stage##SamplerState : (id)sampler atIndex : (NSUInteger)index                  \
	{                                                                                          \
		[self bindSampler:sampler stage:bit clamped:NO min:0 max:0 index:index];           \
	}                                                                                          \
	-(void)set##Stage##SamplerStates : (const id __unsafe_unretained[])samplers withRange      \
		: (NSRange)range                                                                   \
	{                                                                                          \
		for (NSUInteger i = 0; i < range.length; i++) {                                    \
			[self bindSampler:samplers[i]                                              \
				    stage:bit                                                      \
				  clamped:NO                                                       \
				      min:0                                                        \
				      max:0                                                        \
				    index:range.location + i];                                     \
		}                                                                                  \
	}                                                                                          \
	-(void)set##Stage##SamplerState : (id)sampler lodMinClamp : (float)minimum lodMaxClamp     \
		: (float)maximum atIndex : (NSUInteger)index                                       \
	{                                                                                          \
		[self bindSampler:sampler stage:bit clamped:YES min:minimum max:maximum index:index]; \
	}                                                                                          \
	-(void)set##Stage##SamplerStates : (const id __unsafe_unretained[])samplers lodMinClamps   \
		: (const float[])minimums lodMaxClamps : (const float[])maximums withRange         \
		: (NSRange)range                                                                   \
	{                                                                                          \
		for (NSUInteger i = 0; i < range.length; i++) {                                    \
			[self bindSampler:samplers[i]                                              \
				    stage:bit                                                      \
				  clamped:YES                                                      \
				      min:minimums[i]                                              \
				      max:maximums[i]                                              \
				    index:range.location + i];                                     \
		}                                                                                  \
	}                                                                                          \
	-(void)set##Stage##VisibleFunctionTable : (id)table atBufferIndex : (NSUInteger)index      \
	{                                                                                          \
		[self bindBuffer:table stage:bit offset:0 index:index];                            \
	}                                                                                          \
	-(void)set##Stage##VisibleFunctionTables : (const id __unsafe_unretained[])tables          \
		withBufferRange : (NSRange)range                                                   \
	{                                                                                          \
		for (NSUInteger i = 0; i < range.length; i++) {                                    \
			[self bindBuffer:tables[i] stage:bit offset:0 index:range.location + i];   \
		}                                                                                  \
	}

static SetuViewportRecord viewport_record(MTLViewport viewport)
{
	return (SetuViewportRecord){
		.origin_x = viewport.originX,
		.origin_y = viewport.originY,
		.width = viewport.width,
		.height = viewport.height,
		.znear = viewport.znear,
		.zfar = viewport.zfar,
	};
}

@implementation SetuGPURenderEncoder

- (void)bindBuffer:(SetuGPUBuffer *)buffer
	     stage:(uint64_t)stage
	    offset:(NSUInteger)offset
	     index:(NSUInteger)index
{
	[_commands use:buffer];
	SetuStageBuffer command = {
		.stage = stage,
		.buffer = buffer ? buffer->_handle : 0,
		.offset = offset,
		.index = index,
	};
	ENTRY(SetuRenderCodeSetBuffer, command);
}

- (void)bindTexture:(SetuGPUTexture *)texture stage:(uint64_t)stage index:(NSUInteger)index
{
	[_commands use:texture];
	SetuStageTexture command = {.stage = stage, .texture = texture ? texture->_handle : 0, .index = index};
	ENTRY(SetuRenderCodeSetTexture, command);
}

- (void)bindSampler:(SetuGPUSampler *)sampler
	      stage:(uint64_t)stage
	    clamped:(BOOL)clamped
		min:(float)minimum
		max:(float)maximum
	      index:(NSUInteger)index
{
	[_commands use:sampler];
	SetuStageSampler command = {
		.stage = stage,
		.sampler = sampler ? sampler->_handle : 0,
		.index = index,
		.clamped = clamped,
		.lod_min = minimum,
		.lod_max = maximum,
	};
	ENTRY(SetuRenderCodeSetSampler, command);
}

STAGE_BINDINGS(Vertex, MTLRenderStageVertex)
STAGE_BINDINGS(Fragment, MTLRenderStageFragment)
STAGE_BINDINGS(Object, MTLRenderStageObject)
STAGE_BINDINGS(Mesh, MTLRenderStageMesh)
STAGE_BINDINGS(Tile, MTLRenderStageTile)

- (NSUInteger)tileWidth
{
	return _tileWidth;
}

- (NSUInteger)tileHeight
{
	return _tileHeight;
}

- (void)setThreadgroupMemoryLength:(NSUInteger)length offset:(NSUInteger)offset atIndex:(NSUInteger)index
{
	SetuTileThreadgroupMemory command = {.length = length, .offset = offset, .index = index};
	ENTRY(SetuRenderCodeSetTileThreadgroupMemory, command);
}

- (void)dispatchThreadsPerTile:(MTLSize)threads
{
	SetuTileDispatch command = {.threads = {threads.width, threads.height, threads.depth}};
	ENTRY(SetuRenderCodeDispatchThreadsPerTile, command);
}

- (void)setVertexBuffer:(SetuGPUBuffer *)buffer
		 offset:(NSUInteger)offset
	attributeStride:(NSUInteger)stride
		atIndex:(NSUInteger)index
{
	[_commands use:buffer];
	SetuVertexBufferStride command = {
		.buffer = buffer ? buffer->_handle : 0,
		.offset = offset,
		.stride = stride,
		.index = index,
	};
	ENTRY(SetuRenderCodeSetVertexBufferStride, command);
}

- (void)setVertexBufferOffset:(NSUInteger)offset attributeStride:(NSUInteger)stride atIndex:(NSUInteger)index
{
	SetuVertexOffsetStride command = {.offset = offset, .stride = stride, .index = index};
	ENTRY(SetuRenderCodeSetVertexBufferOffsetStride, command);
}

/* The bytes bind as a buffer that then takes the stride. */
- (void)setVertexBytes:(const void *)bytes
		 length:(NSUInteger)length
	attributeStride:(NSUInteger)stride
		atIndex:(NSUInteger)index
{
	[self setVertexBytes:bytes length:length atIndex:index];
	[self setVertexBufferOffset:0 attributeStride:stride atIndex:index];
}

- (void)setVertexBuffers:(const id __unsafe_unretained[])buffers
		 offsets:(const NSUInteger[])offsets
	attributeStrides:(const NSUInteger[])strides
	       withRange:(NSRange)range
{
	for (NSUInteger i = 0; i < range.length; i++) {
		[self setVertexBuffer:buffers[i]
				 offset:offsets[i]
			attributeStride:strides[i]
				atIndex:range.location + i];
	}
}

- (void)setRenderPipelineState:(SetuGPURenderPipeline *)pipeline
{
	[_commands use:pipeline];
	SetuSetPipeline command = {.pipeline = pipeline->_handle};
	ENTRY(pipeline->_tile ? SetuRenderCodeSetTilePipeline : SetuRenderCodeSetPipeline, command);
}

- (void)setViewport:(MTLViewport)viewport
{
	SetuViewportRecord record = viewport_record(viewport);
	setu_stream_entry(_stream, SetuRenderCodeSetViewports, NULL, 0, &record, sizeof(record));
}

- (void)setViewports:(const MTLViewport[])viewports count:(NSUInteger)count
{
	SetuViewportRecord *records = calloc(count, sizeof(*records));
	for (NSUInteger i = 0; i < count; i++) {
		records[i] = viewport_record(viewports[i]);
	}
	setu_stream_entry(_stream, SetuRenderCodeSetViewports, NULL, 0, records, count * sizeof(*records));
	free(records);
}

/* `MTLScissorRect` and the record share their layout. */
- (void)setScissorRect:(MTLScissorRect)rectangle
{
	setu_stream_entry(_stream, SetuRenderCodeSetScissorRects, NULL, 0, &rectangle, sizeof(rectangle));
}

- (void)setScissorRects:(const MTLScissorRect[])rectangles count:(NSUInteger)count
{
	setu_stream_entry(_stream, SetuRenderCodeSetScissorRects, NULL, 0, rectangles, count * sizeof(*rectangles));
}

- (void)setCullMode:(NSUInteger)mode
{
	SetuMode command = {.mode = mode};
	ENTRY(SetuRenderCodeSetCullMode, command);
}

- (void)setFrontFacingWinding:(NSUInteger)winding
{
	SetuMode command = {.mode = winding};
	ENTRY(SetuRenderCodeSetFrontFacingWinding, command);
}

- (void)setDepthBias:(float)bias slopeScale:(float)scale clamp:(float)clamp
{
	SetuDepthBias command = {.constant = bias, .slope = scale, .clamp = clamp};
	ENTRY(SetuRenderCodeSetDepthBias, command);
}

- (void)setDepthStencilState:(SetuGPUDepthStencil *)state
{
	SetuDepthStencilRecord record;
	if (state) {
		record = state->_record;
	} else {
		setu_depth_stencil_record(nil, &record);
	}
	ENTRY(SetuRenderCodeSetDepthStencilState, record);
}

- (void)setStencilFrontReferenceValue:(uint32_t)front backReferenceValue:(uint32_t)back
{
	SetuStencilReference command = {.front = front, .back = back};
	ENTRY(SetuRenderCodeSetStencilReference, command);
}

- (void)setStencilReferenceValue:(uint32_t)value
{
	[self setStencilFrontReferenceValue:value backReferenceValue:value];
}

- (void)setBlendColorRed:(float)red green:(float)green blue:(float)blue alpha:(float)alpha
{
	SetuBlendColor command = {.color = {red, green, blue, alpha}};
	ENTRY(SetuRenderCodeSetBlendColor, command);
}

/* Only a pipeline whose colorAttachmentMappingState inherits the encoder's
 * map renders through it, and only an MTL4 compiler builds one; this
 * device's pipelines map each logical attachment to its physical one, as
 * an Apple GPU's from an MTLRenderPipelineDescriptor do, whatever the map. */
- (void)setColorAttachmentMap:(id)map
{
	(void)map;
}

- (void)setTriangleFillMode:(NSUInteger)mode
{
	SetuMode command = {.mode = mode};
	ENTRY(SetuRenderCodeSetTriangleFillMode, command);
}

- (void)setDepthClipMode:(NSUInteger)mode
{
	SetuMode command = {.mode = mode};
	ENTRY(SetuRenderCodeSetDepthClipMode, command);
}

/* `MTLVertexAmplificationViewMapping` and the record share their layout. */
- (void)setVertexAmplificationCount:(NSUInteger)count viewMappings:(const MTLVertexAmplificationViewMapping *)mappings
{
	setu_stream_entry(_stream, SetuRenderCodeSetVertexAmplification, NULL, 0, mappings,
			   mappings ? count * sizeof(*mappings) : 0);
}

- (void)setVisibilityResultMode:(NSUInteger)mode offset:(NSUInteger)offset
{
	SetuVisibilityMode command = {.mode = mode, .offset = offset};
	ENTRY(SetuRenderCodeSetVisibilityResultMode, command);
}

- (void)setColorStoreAction:(NSUInteger)action atIndex:(NSUInteger)index
{
	SetuColorStoreAction command = {.action = action, .index = index};
	ENTRY(SetuRenderCodeSetColorStoreAction, command);
}

- (void)setDepthStoreAction:(NSUInteger)action
{
	SetuMode command = {.mode = action};
	ENTRY(SetuRenderCodeSetDepthStoreAction, command);
}

- (void)setStencilStoreAction:(NSUInteger)action
{
	SetuMode command = {.mode = action};
	ENTRY(SetuRenderCodeSetStencilStoreAction, command);
}

- (void)setColorStoreActionOptions:(NSUInteger)options atIndex:(NSUInteger)index
{
	SetuColorStoreActionOptions command = {.options = options, .index = index};
	ENTRY(SetuRenderCodeSetColorStoreActionOptions, command);
}

- (void)setDepthStoreActionOptions:(NSUInteger)options
{
	SetuMode command = {.mode = options};
	ENTRY(SetuRenderCodeSetDepthStoreActionOptions, command);
}

- (void)setStencilStoreActionOptions:(NSUInteger)options
{
	SetuMode command = {.mode = options};
	ENTRY(SetuRenderCodeSetStencilStoreActionOptions, command);
}

- (void)barrier:(NSUInteger)scope after:(NSUInteger)after before:(NSUInteger)before
{
	SetuRenderBarrier command = {.scope = scope, .after = after, .before = before};
	ENTRY(SetuRenderCodeMemoryBarrier, command);
}

- (void)memoryBarrierWithScope:(NSUInteger)scope
		   afterStages:(NSUInteger)after
		  beforeStages:(NSUInteger)before
{
	[_commands executeSynchronizationNotifications:0 scope:scope resources:NULL count:0];
	[self barrier:scope after:after before:before];
}

/* A barrier on all the kinds of resources is the wider one the hardware has. */
- (void)memoryBarrierWithResources:(const id __unsafe_unretained[])resources
			     count:(NSUInteger)count
		       afterStages:(NSUInteger)after
		      beforeStages:(NSUInteger)before
{
	[_commands executeSynchronizationNotifications:0 scope:0 resources:resources count:count];
	[self barrier:MTLBarrierScopeBuffers | MTLBarrierScopeTextures | MTLBarrierScopeRenderTargets
		after:after
	       before:before];
}

/* The render stages keep their bits among `MTLStages`; earlier work's stages are all vertex or later. */
- (void)barrierAfterQueueStages:(NSUInteger)after beforeStages:(NSUInteger)before
{
	const NSUInteger render = MTLRenderStageVertex | MTLRenderStageFragment | MTLRenderStageTile
				  | MTLRenderStageObject | MTLRenderStageMesh;
	NSUInteger first = after & render ?: MTLRenderStageVertex | MTLRenderStageFragment;
	NSUInteger second = before & render ?: MTLRenderStageVertex | MTLRenderStageFragment;
	[self barrier:MTLBarrierScopeBuffers | MTLBarrierScopeTextures | MTLBarrierScopeRenderTargets
		after:first
	       before:second];
}

- (void)textureBarrier
{
	[self barrier:MTLBarrierScopeTextures after:MTLRenderStageFragment before:MTLRenderStageFragment];
}

- (void)drawPrimitives:(NSUInteger)primitive
	   vertexStart:(NSUInteger)start
	   vertexCount:(NSUInteger)count
	 instanceCount:(NSUInteger)instances
	  baseInstance:(NSUInteger)base
{
	SetuDrawPrimitives command = {
		.primitive = primitive,
		.vertex_start = start,
		.vertex_count = count,
		.instance_count = instances,
		.base_instance = base,
	};
	ENTRY(SetuRenderCodeDrawPrimitives, command);
}

- (void)drawPrimitives:(NSUInteger)primitive
	   vertexStart:(NSUInteger)start
	   vertexCount:(NSUInteger)count
	 instanceCount:(NSUInteger)instances
{
	[self drawPrimitives:primitive vertexStart:start vertexCount:count instanceCount:instances baseInstance:0];
}

- (void)drawPrimitives:(NSUInteger)primitive vertexStart:(NSUInteger)start vertexCount:(NSUInteger)count
{
	[self drawPrimitives:primitive vertexStart:start vertexCount:count instanceCount:1 baseInstance:0];
}

- (void)drawPrimitives:(NSUInteger)primitive
	    indirectBuffer:(SetuGPUBuffer *)buffer
      indirectBufferOffset:(NSUInteger)offset
{
	[_commands use:buffer];
	SetuDrawIndirect command = {.primitive = primitive, .buffer = buffer->_handle, .offset = offset};
	ENTRY(SetuRenderCodeDrawIndirect, command);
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
	[_commands use:indices];
	SetuDrawIndexed command = {
		.primitive = primitive,
		.index_count = count,
		.index_type = type,
		.index_buffer = indices->_handle,
		.index_buffer_offset = offset,
		.instance_count = instances,
		.base_vertex = vertex,
		.base_instance = base,
	};
	ENTRY(SetuRenderCodeDrawIndexed, command);
}

- (void)drawIndexedPrimitives:(NSUInteger)primitive
		   indexCount:(NSUInteger)count
		    indexType:(NSUInteger)type
		  indexBuffer:(id)indices
	    indexBufferOffset:(NSUInteger)offset
		instanceCount:(NSUInteger)instances
{
	[self drawIndexedPrimitives:primitive
			 indexCount:count
			  indexType:type
			indexBuffer:indices
		  indexBufferOffset:offset
		      instanceCount:instances
			 baseVertex:0
		       baseInstance:0];
}

- (void)drawIndexedPrimitives:(NSUInteger)primitive
		   indexCount:(NSUInteger)count
		    indexType:(NSUInteger)type
		  indexBuffer:(id)indices
	    indexBufferOffset:(NSUInteger)offset
{
	[self drawIndexedPrimitives:primitive
			 indexCount:count
			  indexType:type
			indexBuffer:indices
		  indexBufferOffset:offset
		      instanceCount:1
			 baseVertex:0
		       baseInstance:0];
}

- (void)drawIndexedPrimitives:(NSUInteger)primitive
		    indexType:(NSUInteger)type
		  indexBuffer:(SetuGPUBuffer *)indices
	    indexBufferOffset:(NSUInteger)indexOffset
	       indirectBuffer:(SetuGPUBuffer *)buffer
	 indirectBufferOffset:(NSUInteger)offset
{
	[_commands use:indices];
	[_commands use:buffer];
	SetuDrawIndexedIndirect command = {
		.primitive = primitive,
		.index_type = type,
		.index_buffer = indices->_handle,
		.index_buffer_offset = indexOffset,
		.buffer = buffer->_handle,
		.offset = offset,
	};
	ENTRY(SetuRenderCodeDrawIndexedIndirect, command);
}

- (void)setTessellationFactorBuffer:(SetuGPUBuffer *)buffer
			     offset:(NSUInteger)offset
		     instanceStride:(NSUInteger)stride
{
	[_commands use:buffer];
	SetuFactorBuffer command = {
		.buffer = buffer ? buffer->_handle : 0,
		.offset = offset,
		.instance_stride = stride,
	};
	ENTRY(SetuRenderCodeSetTessellationFactorBuffer, command);
}

- (void)setTessellationFactorScale:(float)scale
{
	SetuFactorScale command = {.scale = scale};
	ENTRY(SetuRenderCodeSetTessellationFactorScale, command);
}

- (SetuPatchSourceRecord)patchSource:(NSUInteger)points
			 patchIndices:(SetuGPUBuffer *)patches
			  patchOffset:(NSUInteger)patchOffset
			 pointIndices:(SetuGPUBuffer *)controls
			  pointOffset:(NSUInteger)controlOffset
{
	[_commands use:patches];
	[_commands use:controls];
	return (SetuPatchSourceRecord){
		.control_points = points,
		.patch_index_buffer = patches ? patches->_handle : 0,
		.patch_index_offset = patchOffset,
		.control_point_index_buffer = controls ? controls->_handle : 0,
		.control_point_index_offset = controlOffset,
	};
}

- (void)drawPatches:(NSUInteger)points
	    patchStart:(NSUInteger)start
	    patchCount:(NSUInteger)count
      patchIndexBuffer:(id)patches
patchIndexBufferOffset:(NSUInteger)offset
	 instanceCount:(NSUInteger)instances
	  baseInstance:(NSUInteger)base
{
	SetuDrawPatches command = {
		.source = [self patchSource:points patchIndices:patches patchOffset:offset pointIndices:nil pointOffset:0],
		.patch_start = start,
		.patch_count = count,
		.instance_count = instances,
		.base_instance = base,
	};
	ENTRY(SetuRenderCodeDrawPatches, command);
}

- (void)drawPatches:(NSUInteger)points
      patchIndexBuffer:(id)patches
patchIndexBufferOffset:(NSUInteger)patchOffset
	indirectBuffer:(SetuGPUBuffer *)buffer
  indirectBufferOffset:(NSUInteger)offset
{
	[_commands use:buffer];
	SetuDrawPatchesIndirect command = {
		.source = [self patchSource:points patchIndices:patches patchOffset:patchOffset pointIndices:nil pointOffset:0],
		.buffer = buffer->_handle,
		.offset = offset,
	};
	ENTRY(SetuRenderCodeDrawPatchesIndirect, command);
}

- (void)drawIndexedPatches:(NSUInteger)points
			patchStart:(NSUInteger)start
			patchCount:(NSUInteger)count
		  patchIndexBuffer:(id)patches
	    patchIndexBufferOffset:(NSUInteger)patchOffset
	   controlPointIndexBuffer:(id)controls
     controlPointIndexBufferOffset:(NSUInteger)controlOffset
		     instanceCount:(NSUInteger)instances
		      baseInstance:(NSUInteger)base
{
	SetuDrawPatches command = {
		.source = [self patchSource:points
			       patchIndices:patches
				patchOffset:patchOffset
			       pointIndices:controls
				pointOffset:controlOffset],
		.patch_start = start,
		.patch_count = count,
		.instance_count = instances,
		.base_instance = base,
	};
	ENTRY(SetuRenderCodeDrawPatches, command);
}

- (void)drawIndexedPatches:(NSUInteger)points
		  patchIndexBuffer:(id)patches
	    patchIndexBufferOffset:(NSUInteger)patchOffset
	   controlPointIndexBuffer:(id)controls
     controlPointIndexBufferOffset:(NSUInteger)controlOffset
		    indirectBuffer:(SetuGPUBuffer *)buffer
	      indirectBufferOffset:(NSUInteger)offset
{
	[_commands use:buffer];
	SetuDrawPatchesIndirect command = {
		.source = [self patchSource:points
			       patchIndices:patches
				patchOffset:patchOffset
			       pointIndices:controls
				pointOffset:controlOffset],
		.buffer = buffer->_handle,
		.offset = offset,
	};
	ENTRY(SetuRenderCodeDrawPatchesIndirect, command);
}

- (void)setObjectThreadgroupMemoryLength:(NSUInteger)length atIndex:(NSUInteger)index
{
	SetuSetThreadgroupMemory command = {.length = length, .index = index};
	ENTRY(SetuRenderCodeSetObjectThreadgroupMemory, command);
}

- (void)drawMeshThreadgroups:(MTLSize)groups
    threadsPerObjectThreadgroup:(MTLSize)object
      threadsPerMeshThreadgroup:(MTLSize)mesh
{
	SetuDrawMesh command = {
		.size = {groups.width, groups.height, groups.depth},
		.object_threads = {object.width, object.height, object.depth},
		.mesh_threads = {mesh.width, mesh.height, mesh.depth},
	};
	ENTRY(SetuRenderCodeDrawMeshThreadgroups, command);
}

- (void)drawMeshThreads:(MTLSize)threads
    threadsPerObjectThreadgroup:(MTLSize)object
      threadsPerMeshThreadgroup:(MTLSize)mesh
{
	SetuDrawMesh command = {
		.size = {threads.width, threads.height, threads.depth},
		.object_threads = {object.width, object.height, object.depth},
		.mesh_threads = {mesh.width, mesh.height, mesh.depth},
	};
	ENTRY(SetuRenderCodeDrawMeshThreads, command);
}

- (void)drawMeshThreadgroupsWithIndirectBuffer:(SetuGPUBuffer *)buffer
			  indirectBufferOffset:(NSUInteger)offset
		   threadsPerObjectThreadgroup:(MTLSize)object
		     threadsPerMeshThreadgroup:(MTLSize)mesh
{
	[_commands use:buffer];
	SetuDrawMeshIndirect command = {
		.buffer = buffer->_handle,
		.offset = offset,
		.object_threads = {object.width, object.height, object.depth},
		.mesh_threads = {mesh.width, mesh.height, mesh.depth},
	};
	ENTRY(SetuRenderCodeDrawMeshIndirect, command);
}

- (void)executeCommandsInBuffer:(SetuGPUIndirectCommandBuffer *)buffer withRange:(NSRange)range
{
	[_commands use:buffer];
	SetuIndirectRange command = {.buffer = buffer->_handle, .first = range.location, .count = range.length};
	ENTRY(SetuIndirectCodeExecute, command);
}

- (void)executeCommandsInBuffer:(SetuGPUIndirectCommandBuffer *)buffer
		 indirectBuffer:(SetuGPUBuffer *)ranges
	   indirectBufferOffset:(NSUInteger)offset
{
	[_commands use:buffer];
	[_commands use:ranges];
	SetuExecuteIndirect command = {.buffer = buffer->_handle, .range_buffer = ranges->_handle, .offset = offset};
	ENTRY(SetuIndirectCodeExecuteIndirect, command);
}

@end

/*
 * A child encoder writes a stream of its own, which `endEncoding` of the
 * parallel encoder joins in the order they were made, starting each from
 * Metal's default state as a pass does.
 */
@interface SetuGPUChildEncoder : SetuGPURenderEncoder
@end

@implementation SetuGPUChildEncoder

- (void)dealloc
{
	if (_stream) {
		setu_stream_free(_stream);
		free(_stream);
	}
}

- (void)endEncoding
{
}

@end

@implementation SetuGPUParallelEncoder {
	NSMutableArray *_children;
	os_unfair_lock _lock;
}

- (instancetype)initWithCommandBuffer:(SetuGPUCommandBuffer *)commands stream:(SetuStream *)stream
{
	self = [super initWithCommandBuffer:commands stream:stream];
	if (self) {
		_children = [NSMutableArray arrayWithCapacity:8];
		_lock = OS_UNFAIR_LOCK_INIT;
	}
	return self;
}

- (id)renderCommandEncoder
{
	SetuStream *stream = calloc(1, sizeof(*stream));
	SetuGPUChildEncoder *child = [[SetuGPUChildEncoder alloc] initWithCommandBuffer:_commands stream:stream];
	child->_tileWidth = _tileWidth;
	child->_tileHeight = _tileHeight;
	[child setCullMode:MTLCullModeNone];
	[child setFrontFacingWinding:MTLWindingClockwise];
	[child setTriangleFillMode:MTLTriangleFillModeFill];
	[child setDepthClipMode:MTLDepthClipModeClip];
	[child setDepthBias:0 slopeScale:0 clamp:0];
	[child setDepthStencilState:nil];
	[child setStencilReferenceValue:0];
	[child setBlendColorRed:0 green:0 blue:0 alpha:0];
	[child setVisibilityResultMode:MTLVisibilityResultModeDisabled offset:0];
	os_unfair_lock_lock(&_lock);
	[_children addObject:child];
	os_unfair_lock_unlock(&_lock);
	return child;
}

- (void)endEncoding
{
	for (NSUInteger i = 0; i < _children.count; i++) {
		SetuGPUChildEncoder *child = [_children objectAtIndex:i];
		setu_stream_append(_stream, child->_stream);
		setu_stream_free(child->_stream);
		free(child->_stream);
		child->_stream = NULL;
	}
	[super endEncoding];
}

- (void)setColorStoreAction:(NSUInteger)action atIndex:(NSUInteger)index
{
	SetuColorStoreAction command = {.action = action, .index = index};
	ENTRY(SetuRenderCodeSetColorStoreAction, command);
}

- (void)setDepthStoreAction:(NSUInteger)action
{
	SetuMode command = {.mode = action};
	ENTRY(SetuRenderCodeSetDepthStoreAction, command);
}

- (void)setStencilStoreAction:(NSUInteger)action
{
	SetuMode command = {.mode = action};
	ENTRY(SetuRenderCodeSetStencilStoreAction, command);
}

- (void)setColorStoreActionOptions:(NSUInteger)options atIndex:(NSUInteger)index
{
	SetuColorStoreActionOptions command = {.options = options, .index = index};
	ENTRY(SetuRenderCodeSetColorStoreActionOptions, command);
}

- (void)setDepthStoreActionOptions:(NSUInteger)options
{
	SetuMode command = {.mode = options};
	ENTRY(SetuRenderCodeSetDepthStoreActionOptions, command);
}

- (void)setStencilStoreActionOptions:(NSUInteger)options
{
	SetuMode command = {.mode = options};
	ENTRY(SetuRenderCodeSetStencilStoreActionOptions, command);
}

@end
