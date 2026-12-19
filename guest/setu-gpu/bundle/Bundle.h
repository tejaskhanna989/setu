/*
 * The Metal plugin: Metal's objects over the native service, through the gate
 * page the kext maps into the task.
 *
 * Objects hold the service's handles; encoders write the command stream a
 * commit replays, and nothing else crosses. What a CPU reaches is the task's
 * own memory, which the kext wires and the GPU imports.
 */
#pragma once

#include "Metal.h"
#include <SetuGPU/Interface.h>
#include <SetuGPU/Wire.h>
#include <setu/gate.h>

/* The gate page of one device in this task. */
typedef struct {
	io_connect_t connect;
	volatile uint64_t *page;
} SetuGate;

/* Why a call failed: its status, the service's reason, and the gate's fault for
 * a call the service never completed. */
typedef struct {
	uint32_t status;
	uint64_t fault;
	char reason[160];
} SetuFailure;

/* The memory a call's records name, which the call maps before it runs. */
typedef struct {
	const SetuSpan *reads, *writes;
	size_t read_count, write_count;
} SetuSpans;

/*
 * Runs one operation and answers its status. A page may be away when the service
 * copies it, so the call touches `response` and `spans`, and touches them again
 * if the service found one gone. `failure` may be NULL.
 */
uint32_t setu_gate_call(SetuGate *gate, uint32_t operation, const void *request, size_t request_bytes,
			 void *response, size_t response_bytes, SetuSpans spans, SetuFailure *failure);

/* The Mach-O CPU type of a universal library's AIR slice, the code this device
 * compiles and its target architecture. */
#define CPU_TYPE_AIR64 0x01000017u

/* A call of operation `name`, whose records' types the compiler checks. */
#define SETU_CALL_SPANS(gate, name, request, response, spans, failure)                            \
	({                                                                                         \
		const Setu##name##Call *call_request = (request);                                 \
		Setu##name##Reply *call_response = (response);                                    \
		setu_gate_call((gate), SetuOperation##name, call_request, sizeof(*call_request), \
				call_response, sizeof(*call_response), (spans), (failure));        \
	})
#define SETU_CALL(gate, name, request, response, failure)                                         \
	SETU_CALL_SPANS(gate, name, request, response, (SetuSpans){0}, failure)

static inline SetuSpan setu_span(const void *address, size_t length)
{
	return (SetuSpan){.address = (uint64_t)address, .length = length};
}

/* An NSError of `domain` from a failed call. */
NSError *setu_error(NSString *domain, NSInteger code, const SetuFailure *failure);
/* Says in the system log and the host's, once for each, that `what` could not
 * be done. Until `setu_report_to` names a gate, only in the system log. */
void setu_report_to(SetuGate *gate);
void setu_report(const char *what, const SetuFailure *failure);

/* A growing command stream. */
typedef struct {
	uint8_t *bytes;
	size_t length, capacity;
} SetuStream;

void setu_stream_entry(SetuStream *stream, uint32_t code, const void *record, size_t record_bytes,
			const void *data, size_t data_bytes);
void setu_stream_append(SetuStream *stream, const SetuStream *other);
void setu_stream_free(SetuStream *stream);

/* The descriptors' records; a nil descriptor is the default one. */
void setu_texture_record(id descriptor, SetuTextureDescriptorRecord *record);
void setu_depth_stencil_record(id descriptor, SetuDepthStencilRecord *record);

@class SetuGPUCommandBuffer, SetuGPUEvent, SetuGPUFunction, SetuGPUIndirectCommandBuffer, SetuGPUTexture;

/* `_reportedSeed`: a seed was reported. */
#define SETU_SEED_KNOWN (1ull << 32)

/* MTLAddDevice asserts both protocols on the device itself. */
@interface SetuGPUDevice : _MTLDevice <MTLDevice, MTLDeviceSPI> {
@public
	SetuGate _gate;
	SetuBlock *_capabilities;
	BOOL _metalAssertionsEnabled;
}
- (instancetype)initWithAcceleratorPort:(io_service_t)port;
- (uint64_t)registryID;
/* `length` bytes of new memory at *contents wired for the GPU; 0 on failure. */
- (uint64_t)importLength:(uint64_t)length contents:(void **)contents failure:(SetuFailure *)failure;
/* Wires the task's memory at `address`; 0 on failure. */
- (uint64_t)importAddress:(void *)address length:(uint64_t)length failure:(SetuFailure *)failure;
/* Completes `buffer` once the service reaches its serial. */
- (void)track:(SetuGPUCommandBuffer *)buffer;
/* Completes `buffer`, whose commit `failure` refused. */
- (void)failed:(SetuGPUCommandBuffer *)buffer with:(SetuFailure)failure;
/* Publishes `event` at each completion until the service reaches `value`,
 * which a refused command buffer's replayed signal applies. */
- (void)settle:(SetuGPUEvent *)event at:(uint64_t)value;
- (void)releaseHandle:(uint64_t)handle;
/* Releases `handle` once the GPU completes everything committed so far,
 * keeping `slab` until then. */
- (void)releaseHandleAfterWork:(uint64_t)handle slab:(id)slab;
/* A shared buffer placed in a heap of the device's own, or nil. */
- (id)pooledBufferWithLength:(NSUInteger)length options:(NSUInteger)options;
/* The serial of a commit the service accepted. */
- (void)noteSubmitted:(uint64_t)serial;
/* The host seconds of a GPU timestamp, as `GPUStartTime` counts them. */
- (CFTimeInterval)secondsOfTick:(uint64_t)tick;
/* Indirect command buffers with encoding the next commit takes. */
- (void)noteIndirect:(SetuGPUIndirectCommandBuffer *)buffer;
- (void)forgetIndirect:(SetuGPUIndirectCommandBuffer *)buffer;
- (void)flushIndirect;
/* Textures the service keeps in device memory (`TextureResponse.copied`),
 * held weakly: every commit reports those whose surface's seed changed. */
- (void)noteCopied:(SetuGPUTexture *)texture;
/* The live ones, or nil when there are none. */
- (NSArray *)copiedTextures;
- (SetuFormatAlignmentsResponse)alignmentsOfFormat:(NSUInteger)format;
/* Event waiters sleep between completion notifications: `wakes` counts the
 * notifications and the CPU signals of this process's events, and a waiter
 * sleeps until the count passes the one it read, or for `milliseconds`. */
- (uint64_t)wakes;
- (void)wakeWaiters;
- (void)waitForWakeAfter:(uint64_t)wakes milliseconds:(uint64_t)milliseconds;
@end

@interface SetuGPUDevice (Resources)
- (id)newTextureWithDescriptor:(id)descriptor;
- (id)newBufferWithLength:(NSUInteger)length options:(NSUInteger)options;
/* A heap of `record`, which imports the task's memory for a CPU-visible one. */
- (id)newHeapWithRecord:(SetuHeapDescriptorRecord)record;
- (id)newSharedEventWithMachPort:(mach_port_t)port;
@end

@interface SetuGPUDevice (Pipelines)
/* A pipeline of `descriptor`; a nonzero `archive` is the one it compiles into. */
- (id)renderPipeline:(id)descriptor
	     options:(NSUInteger)options
	  reflection:(id *)reflection
	     archive:(uint64_t)archive
	       error:(NSError **)error;
- (id)meshPipeline:(id)descriptor
	   options:(NSUInteger)options
	reflection:(id *)reflection
	   archive:(uint64_t)archive
	     error:(NSError **)error;
- (id)computePipeline:(id)descriptor
	      options:(NSUInteger)options
	   reflection:(id *)reflection
	      archive:(uint64_t)archive
		error:(NSError **)error;
- (id)tilePipeline:(id)descriptor
	   options:(NSUInteger)options
	reflection:(id *)reflection
	   archive:(uint64_t)archive
	     error:(NSError **)error;
@end

/* Library.m: the dynamic library in the file at path, which the libraries
 * linking it load by install name. */
@interface SetuGPUDevice (Libraries)
- (id)dynamicLibraryAtPath:(NSString *)path error:(NSError **)error;
@end

/* Stitching.m; an archive checks the libraries added to it. */
@interface SetuGPUDevice (Stitching)
- (id)newLibraryWithStitchedDescriptor:(id)descriptor error:(NSError **)error;
@end

/* What holds a service handle. */
@interface SetuGPUObject : NSObject {
@public
	SetuGPUDevice *_device;
	uint64_t _handle;
}
@property(copy) NSString *label;
- (instancetype)initWithDevice:(SetuGPUDevice *)device handle:(uint64_t)handle;
- (SetuGPUDevice *)device;
@end

@interface SetuGPUResource : SetuGPUObject <MTLResource, MTLAllocation> {
@public
	NSUInteger _options;
	NSUInteger _allocatedSize, _heapOffset;
	id _heap;
	BOOL _aliasable;
	/* Its MTLPurgeableState, zero for the NonVolatile it starts in. */
	NSUInteger _purgeable;
	/* The process its memory counts toward, as `setResponsibleProcess:` names it. */
	int _responsibleProcess;
}
@end

@interface SetuGPUBuffer : SetuGPUResource <MTLBuffer> {
@public
	void *_contents;
	NSUInteger _length;
	uint64_t _gpuAddress;
	/* Memory of the bundle's own, unmapped with the buffer. */
	uint64_t _mappedBytes;
	void (^_deallocator)(void *, NSUInteger);
	/* The device's own heap this buffer was placed in, which the app never
	 * sees; its place is given back once the GPU is past it. */
	id _slab;
	/* The IOSurface the buffer lies in, which its deallocator keeps. */
	IOSurfaceRef _surface;
}
- (instancetype)initWithDevice:(SetuGPUDevice *)device
		      response:(const SetuBufferResponse *)response
		       options:(NSUInteger)options
			length:(NSUInteger)length;
- (id)newTextureWithDescriptor:(id)descriptor
			offset:(NSUInteger)offset
		   bytesPerRow:(NSUInteger)bytesPerRow
		  secondOffset:(NSUInteger)secondOffset
	     secondBytesPerRow:(NSUInteger)secondBytesPerRow
		 surfaceFormat:(uint32_t)surfaceFormat;
@end

@interface SetuGPUTexture : SetuGPUResource <MTLTexture> {
@public
	uint64_t _resourceID;
	NSUInteger _textureType, _pixelFormat, _width, _height, _depth;
	NSUInteger _mipmapLevelCount, _sampleCount, _arrayLength, _usage;
	NSUInteger _bufferOffset, _bufferBytesPerRow, _firstMipmapInTail, _tailSizeInBytes;
	NSUInteger _parentLevel, _parentSlice;
	MTLTextureSwizzleChannels _swizzle;
	/* A view's minLOD, in its levels. */
	float _minLOD;
	/* _drawable: made for a layer's drawable (a descriptor's private
	 * isDrawable), as a view of one is. */
	BOOL _sparse, _shareable, _gpuOptimized, _drawable;
	id _buffer, _parent;
	IOSurfaceRef _surface;
	NSUInteger _surfacePlane;
	SetuTextureDescriptorRecord _record;
	/* The pixel format's block, asked for at the first CPU transfer: a zero
	 * width until then. */
	SetuFormatAlignmentsResponse _block;
	/* The service keeps it in device memory (`TextureResponse.copied`), which
	 * it refreshes from the surface when a commit reports a new seed. */
	BOOL _copied;
	/* The surface's seed a commit the service accepted last reported, with
	 * SETU_SEED_KNOWN; 0 before any. */
	_Atomic(uint64_t) _reportedSeed;
}
- (instancetype)initWithDevice:(SetuGPUDevice *)device
		      response:(const SetuTextureResponse *)response
			record:(const SetuTextureDescriptorRecord *)record;
- (instancetype)initWithDevice:(SetuGPUDevice *)device
		      response:(const SetuTextureResponse *)response
		    descriptor:(id)descriptor;
@end

@interface SetuGPUSampler : SetuGPUObject <MTLSamplerState> {
@public
	uint64_t _resourceID;
}
@end

/* Encoded by value at each use: the service keeps no depth-stencil objects. */
@interface SetuGPUDepthStencil : NSObject <MTLDepthStencilState> {
@public
	SetuDepthStencilRecord _record;
	SetuGPUDevice *_device;
}
@property(copy) NSString *label;
@end

@interface SetuGPUHeap : SetuGPUObject <MTLHeap> {
@public
	void *_contents;
	NSUInteger _size, _options, _type;
	uint64_t _mappedBytes;
	/* The device's pooled buffers placed in it that are not yet released. */
	NSUInteger _pooled;
	/* Its MTLPurgeableState, zero for the NonVolatile it starts in. */
	NSUInteger _purgeable;
}
- (id)newBufferWithLength:(NSUInteger)length options:(NSUInteger)options;
@end

/* setPurgeableState: of what `slot` holds: the state it was in. The device
 * never reclaims memory, so a volatile resource stays volatile until set
 * otherwise; an emptied one's contents are undefined. */
NSUInteger setu_purgeable_state(NSUInteger *slot, NSUInteger state);

@interface SetuGPUFence : NSObject <MTLFence> {
@public
	SetuGPUDevice *_device;
}
@property(copy) NSString *label;
@end

/* A texture view pool: a buffer of its entries' view IDs, ViewPool.m. */
@interface SetuGPUTextureViewPool : NSObject <MTLTextureViewPool> {
@public
	SetuGPUDevice *_device;
	NSUInteger _count;
	/* The shared buffer of each entry's view ID, or zero. */
	SetuGPUBuffer *_table;
	/* Each entry's view, which the pool keeps. */
	__strong id *_views;
	os_unfair_lock _lock;
}
@property(copy) NSString *label;
@end

/* A rasterization rate map, which renders at full quality: RateMap.m. */
@interface SetuGPURateMap : NSObject <MTLRasterizationRateMap> {
@public
	SetuGPUDevice *_device;
	MTLSize _screenSize;
	NSUInteger _layerCount;
}
@property(copy) NSString *label;
@end

/*
 * A shared event is a kernel IOSurface event, as Apple's are, so its port
 * reaches IOSurface clients, the display and other processes, and a service
 * event the GPU signals and waits on. The two meet at what each side can
 * observe: a command buffer's completion raises the kernel event to the
 * service's value, a GPU wait the GPU alone cannot satisfy listens for the
 * kernel event, and CPU reads, sets and waits take both.
 */
@interface SetuGPUEvent : IOSurfaceSharedEvent <MTLSharedEvent> {
@public
	SetuGPUDevice *_device;
	uint64_t _handle;
}
@property(copy) NSString *label;
/* A new kernel event, or the one `port` names, beside service event `handle`. */
- (instancetype)initWithDevice:(SetuGPUDevice *)device handle:(uint64_t)handle port:(mach_port_t)port;
- (SetuGPUDevice *)device;
/* After a command buffer that signals it completes. */
- (void)publish;
/* Publishes, and whether the service's value reached `value`. */
- (BOOL)publishReaching:(uint64_t)value;
/* Before the GPU waits for `value`. */
- (void)forwardAt:(uint64_t)value;
@end

/* This device's event for `event`, any IOSurface event; nil for another kind. */
SetuGPUEvent *setu_event(SetuGPUDevice *device, id event);

@interface SetuGPULibrary : SetuGPUObject <MTLLibrary, MTLDynamicLibrary> {
@public
	BOOL _identified;
	NSUInteger _type;
	NSString *_installName;
	/* The path of the file it was read from, whose directory `@loader_path`
	 * names. */
	NSString *_path;
	/* The dynamic libraries it links, by install name, loaded as pipelines
	 * first need them. */
	NSArray *_linkedNames;
	NSMutableDictionary *_linked;
	os_unfair_lock _linkLock;
}
- (NSUInteger)type;
/* Libraries to `preloaded`, the dynamic libraries this one links that none
 * of them provides: nil, with *error set, when one does not load. */
- (NSArray *)libraries:(NSArray *)preloaded withLinked:(NSError **)error;
- (BOOL)link:(NSMutableArray *)libraries error:(NSError **)error;
@end

/* The AIR Metal `source` compiles to under `MTLCompileOptions`. */
NSData *setu_compile_source(NSString *source, id options, NSError **error);

/* `MTLBinaryArchive`: the service's pipeline cache. */
@interface SetuGPUBinaryArchive : SetuGPUObject <MTLBinaryArchive>
@end

/* `MTLVertexAttribute` and `MTLAttribute`. */
@interface SetuGPUAttribute : NSObject
@property(copy) NSString *name;
@property NSUInteger attributeIndex, attributeType;
@property(getter=isActive) BOOL active;
@property(getter=isPatchData) BOOL patchData;
@property(getter=isPatchControlPointData) BOOL patchControlPointData;
@end

/* `MTLFunctionConstant`. */
@interface SetuGPUFunctionConstant : NSObject
@property(copy) NSString *name;
@property NSUInteger type, index;
@property BOOL required;
@end

/* Every `MTLType`: which selectors mean something follows from `dataType`. */
@interface SetuGPUType : NSObject {
@public
	NSUInteger _dataType;
	SetuGPUType *_element;
	NSArray *_members;
	/* How far an array's elements are apart in an argument buffer. */
	NSUInteger _stride;
}
@property NSUInteger elementType, arrayLength, argumentIndexStride;
@property NSUInteger access, alignment, dataSize, textureType, textureDataType;
@property BOOL elementIsArgumentBuffer, isDepthTexture;
- (NSUInteger)dataType;
- (NSUInteger)stride;
@end

/* `MTLStructMember`. */
@interface SetuGPUMember : NSObject {
@public
	SetuGPUType *_type;
}
@property(copy) NSString *name;
@property NSUInteger dataType, offset, argumentIndex;
@end

/* Every `MTLBinding`: buffers', textures', threadgroup memory's and payloads'. */
@interface SetuGPUBinding : NSObject <MTLBufferBinding, MTLTextureBinding, MTLThreadgroupBinding, MTLObjectPayloadBinding> {
@public
	BOOL _used;
	SetuGPUType *_typeInfo;
}
@property(copy) NSString *name;
@property NSUInteger type, access, index, arrayLength;
@property NSUInteger bufferAlignment, bufferDataSize, bufferDataType;
@property NSUInteger threadgroupMemoryAlignment, threadgroupMemoryDataSize;
@property NSUInteger objectPayloadAlignment, objectPayloadDataSize;
@property NSUInteger textureType, textureDataType;
@property BOOL isDepthTexture;
@end

@interface SetuGPUReflection : NSObject
+ (NSArray *)bindingsOfFunction:(SetuGPUFunction *)function;
@end

/* `MTLRenderPipelineReflection`. */
@interface SetuGPURenderReflection : NSObject
@property(copy) NSArray *vertexBindings, *fragmentBindings, *objectBindings, *meshBindings, *tileBindings;
@end

/* `MTLFunctionReflection`. */
@interface SetuGPUFunctionReflection : NSObject
@property(copy) NSArray *bindings;
@property(copy) NSString *userAnnotation;
@end

/* `MTLComputePipelineReflection`. */
@interface SetuGPUComputeReflection : NSObject
@property(copy) NSArray *bindings;
@end

@interface SetuGPUArgumentEncoder : NSObject <MTLArgumentEncoder> {
@public
	NSUInteger _encodedLength, _alignment;
}
@property(copy) NSString *label;
- (instancetype)initWithDevice:(SetuGPUDevice *)device
		 encodedLength:(NSUInteger)length
		     alignment:(NSUInteger)alignment;
- (void)addSlotAt:(NSUInteger)index offset:(NSUInteger)offset;
- (void)addType:(SetuGPUType *)type offset:(NSUInteger)offset index:(NSUInteger)index;
@end

@interface SetuGPUFunction : SetuGPUObject <MTLFunction> {
@public
	SetuGPULibrary *_library;
	NSString *_name;
	NSUInteger _functionType, _patchType;
	NSInteger _patchControlPointCount;
	NSArray *_attributes;
	NSDictionary *_constants;
	/* `bitCodeHash`: the SHA-256 of its AIR module. */
	uint8_t _bitCodeHash[32];
}
- (instancetype)initWithLibrary:(SetuGPULibrary *)library handle:(uint64_t)handle name:(NSString *)name;
@end

@interface SetuGPURenderPipeline : SetuGPUObject <MTLRenderPipelineState> {
@public
	id _descriptor;
	uint64_t _resourceID;
	NSUInteger _maxTotalThreadsPerObjectThreadgroup, _maxTotalThreadsPerMeshThreadgroup;
	/* The most threadgroups a mesh grid launches, as the descriptor fixes it. */
	NSUInteger _maxTotalThreadgroupsPerMeshGrid;
	/* The object and mesh threadgroup sizes it fixes, zero for none. */
	MTLSize _requiredObjectThreads, _requiredMeshThreads;
	NSUInteger _objectThreadExecutionWidth, _meshThreadExecutionWidth;
	BOOL _supportIndirectCommandBuffers;
	/* Each stage's linked functions, which handles are found by name in. */
	id _vertexLinked, _fragmentLinked, _objectLinked, _meshLinked;
	/* A tile pipeline, which the service holds as a kernel: its most
	 * threads per tile, whether they match the tile, and its linked
	 * functions. */
	BOOL _tile, _threadgroupSizeMatchesTileSize;
	NSUInteger _maxTotalThreadsPerTileThreadgroup;
	MTLSize _requiredTileThreads;
	id _tileLinked;
	/* The bytes of each sample of its fragment function's imageblock data,
	 * or of its tile function's explicit imageblock. */
	NSUInteger _imageblockSampleLength;
}
@end

@interface SetuGPUComputePipeline : SetuGPUObject <MTLComputePipelineState> {
@public
	id _descriptor;
	uint64_t _resourceID;
	NSUInteger _maxTotalThreadsPerThreadgroup, _threadExecutionWidth;
	NSUInteger _staticThreadgroupMemoryLength;
	/* The bytes of each element of the kernel's explicit imageblock. */
	NSUInteger _imageblockBytes;
	BOOL _supportIndirectCommandBuffers;
	/* What the descriptor fixes: the threadgroup size, zero for none, and
	 * the forward progress usage. */
	MTLSize _requiredThreads;
	NSInteger _forwardProgress;
	id _linked;
}
@end

@interface SetuGPUFunctionHandle : NSObject <MTLFunctionHandle> {
@public
	uint64_t _value;
	SetuGPUFunction *_function;
}
@end

@interface SetuGPUFunctionTable : SetuGPUBuffer <MTLVisibleFunctionTable> {
@public
	NSUInteger _functionCount;
}
@end

@interface SetuGPUIndirectCommandBuffer : SetuGPUResource <MTLIndirectCommandBuffer> {
@public
	NSUInteger _size;
	uint64_t _resourceID;
}
- (void)flush;
/* The address shaders encode commands through, which makes the buffer
 * GPU-resident when first asked for. */
- (MTLResourceID)gpuResourceID;
@end

/* A command of an indirect command buffer, which encoding addresses. */
@interface SetuGPUIndirectRenderCommand : NSObject <MTLIndirectRenderCommand> {
@public
	SetuGPUIndirectCommandBuffer *_buffer;
	NSUInteger _index;
}
@end

@interface SetuGPUIndirectComputeCommand : NSObject <MTLIndirectComputeCommand> {
@public
	SetuGPUIndirectCommandBuffer *_buffer;
	NSUInteger _index;
}
@end

@interface SetuGPUCounter : NSObject <MTLCounter>
@property(copy) NSString *name;
@end

@interface SetuGPUCounterSet : NSObject <MTLCounterSet> {
@public
	uint64_t _code;
}
@property(copy) NSString *name;
@property(copy) NSArray *counters;
+ (instancetype)setWithCode:(uint64_t)code;
@end

@interface SetuGPUCounterSampleBuffer : SetuGPUObject <MTLCounterSampleBuffer> {
@public
	NSUInteger _sampleCount, _valuesPerSample;
}
@end

/* What `Logging.m` reads messages from once no command buffer using it runs. */
@interface SetuGPULogState : NSObject <MTLLogState>
- (uint64_t)bufferHandle;
- (void)commandBufferStarted;
- (void)commandBufferEnded;
@end

@interface SetuGPUDevice (Logging)
- (SetuGPULogState *)environmentLogState;
- (SetuGPULogState *)logStateWithCapacity:(NSInteger)capacity level:(NSInteger)level error:(NSError **)error;
@end

@interface SetuGPUQueue : NSObject <MTLCommandQueue> {
@public
	SetuGPUDevice *_device;
	SetuGPULogState *_logState;
	/* Names the queue to the service, which keeps each queue's order. */
	uint64_t _identity;
	/* The priorities callers set, which the device's one priority serves:
	 * Apple's queues start at 1 and, in the background, 2. */
	_Atomic NSUInteger _gpuPriority, _backgroundGPUPriority;
}
@property(copy) NSString *label;
/* Where completion handlers run, in place of the device's own queue. */
@property(strong) id completionQueue;
- (instancetype)initWithDevice:(SetuGPUDevice *)device;
- (void)enqueue:(SetuGPUCommandBuffer *)buffer;
- (void)flush;
@end

/* Error records use only execution state known at the service boundary. */
@interface SetuGPUEncoderInfo : NSObject <MTLCommandBufferEncoderInfo>
@property(copy) NSString *label;
@property(copy) NSArray *debugSignposts;
@property NSInteger errorState;
@end

NSError *setu_command_error(const SetuFailure *failure, NSArray *encoders, BOOL submitted);
id setu_empty_logs(void);

@interface SetuGPUCommandBuffer : NSObject <MTLCommandBuffer> {
@public
	SetuGPUDevice *_device;
	SetuGPUQueue *_queue;
	SetuStream _stream;
	NSMutableArray *_retained;
	/* The textures kept in device memory its commit reports, each with the
	 * seed reported, as texture then seed: noted once the service accepts it. */
	NSMutableArray *_seeds;
	SetuGPULogState *_logState;
	uint64_t _serial;
	_Atomic(bool) _committed;
	/* `userDictionary`, made at its first ask. */
	NSMutableDictionary *_userDictionary;
}
@property(copy) NSString *label;
@property NSUInteger errorOptions;
/* Held for its reader: no memory here is protected. */
@property NSUInteger protectionOptions;
- (instancetype)initWithQueue:(SetuGPUQueue *)queue
	    retainsReferences:(BOOL)retains
		     logState:(SetuGPULogState *)logState;
/* Keeps `object` until the command buffer completes, unless it retains none. */
- (void)use:(id)object;
- (SetuGPUEncoderInfo *)recordEncoder;
- (void)submit;
/* On the device's queue, ahead of completion. */
- (void)didSchedule;
- (void)beginRender:(id)descriptor;
/* The service finished the command buffer, or `failure` ended it. */
- (void)didCompleteWith:(const SetuFailure *)failure;
/* Metal's synchronization notifications (SPI of `_MTLCommandBuffer`, probed
 * on macOS 27.2): `addSynchronizationNotification:` keeps a block, which is
 * called with the command buffer and a SetuSynchronization at each memory
 * barrier an encoder encodes (phase 0, with the barrier's scope or
 * resources), at each encoder's end (phase 1) and at commit (phase 2). A
 * block that answers YES is done and dropped; phases 2 and 3 drop every
 * block. MetalFX waits for them. */
- (void)addSynchronizationNotification:(BOOL (^)(id, const void *))block;
- (void)executeSynchronizationNotifications:(int)phase;
- (void)executeSynchronizationNotifications:(int)phase
				      scope:(uint64_t)scope
				  resources:(const id __unsafe_unretained *)resources
				      count:(uint64_t)count;
@end

/* The commands an encoder writes, into its command buffer's stream or its own. */
@interface SetuGPUEncoder : NSObject <MTLCommandEncoder> {
@public
	SetuGPUCommandBuffer *_commands;
	SetuStream *_stream;
}
@property(copy) NSString *label;
- (instancetype)initWithCommandBuffer:(SetuGPUCommandBuffer *)commands stream:(SetuStream *)stream;
/* Samples a descriptor's `sampleBufferAttachments` ask at the encoder's two ends. */
- (void)sampleAttachments:(id)attachments;
- (void)endEncoding;
- (void)sampleCountersInBuffer:(SetuGPUCounterSampleBuffer *)buffer
		 atSampleIndex:(NSUInteger)index
		   withBarrier:(BOOL)barrier;
@end

@interface SetuGPUBlitEncoder : SetuGPUEncoder <MTLBlitCommandEncoder>
@end

@interface SetuGPUComputeEncoder : SetuGPUEncoder <MTLComputeCommandEncoder> {
@public
	NSUInteger _dispatchType;
}
@end

@interface SetuGPURenderEncoder : SetuGPUEncoder <MTLRenderCommandEncoder> {
@public
	/* The pass's tile size, which tile dispatches cover the targets with. */
	NSUInteger _tileWidth, _tileHeight;
}
- (void)setCullMode:(NSUInteger)mode;
- (void)setFrontFacingWinding:(NSUInteger)winding;
- (void)setTriangleFillMode:(NSUInteger)mode;
- (void)setDepthClipMode:(NSUInteger)mode;
- (void)setDepthBias:(float)bias slopeScale:(float)scale clamp:(float)clamp;
- (void)setDepthStencilState:(SetuGPUDepthStencil *)state;
- (void)setStencilReferenceValue:(uint32_t)value;
- (void)setBlendColorRed:(float)red green:(float)green blue:(float)blue alpha:(float)alpha;
- (void)setVisibilityResultMode:(NSUInteger)mode offset:(NSUInteger)offset;
@end

@interface SetuGPUResourceStateEncoder : SetuGPUEncoder <MTLResourceStateCommandEncoder>
@end

@interface SetuGPUParallelEncoder : SetuGPUEncoder <MTLParallelRenderCommandEncoder> {
@public
	NSUInteger _tileWidth, _tileHeight;
}
@end

/* A render pass descriptor's tile size as Apple's GPUs take it: 32 by 32
 * pixels by default, a height of at least 16 and at most the width. */
void setu_tile_size(id descriptor, NSUInteger *width, NSUInteger *height);
