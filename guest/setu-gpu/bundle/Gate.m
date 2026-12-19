/* The gate call, failures and the command stream. */
#include "Bundle.h"

#define PAGE 0x4000u

/* Maps each page of `span`. Touching an output keeps what it holds. */
static void touch(SetuSpan span, bool write)
{
	if (span.length == 0) {
		return;
	}
	uint64_t last = span.address + span.length - 1;
	for (uint64_t page = span.address; page <= last; page = (page & ~(uint64_t)(PAGE - 1)) + PAGE) {
		if (write) {
			__atomic_fetch_or((uint8_t *)page, 0, __ATOMIC_RELAXED);
		} else {
			(void)*(volatile uint8_t *)page;
		}
	}
}

/* Tries for a span the service cannot reach. The pager takes back a page at
 * most a few times; past this, mapping it again will not help. */
#define MAX_UNMAPPED 1024u

/* Tries for a call the service never read whose gate names no fault. */
#define MAX_UNREAD 16u

/* Fails a call whose memory stays out of reach, naming what it could not map. */
static void report_unreachable(uint32_t operation, SetuSpans spans, SetuFailure *failure)
{
	NSMutableString *named = [NSMutableString new];
	for (size_t i = 0; i < spans.read_count; i++) {
		[named appendFormat:@" read %llx+%llx", spans.reads[i].address, spans.reads[i].length];
	}
	for (size_t i = 0; i < spans.write_count; i++) {
		[named appendFormat:@" write %llx+%llx", spans.writes[i].address, spans.writes[i].length];
	}
	NSString *what = [NSString stringWithFormat:@"operation %u, unreachable after %u tries:%@", operation,
						    MAX_UNMAPPED, named];
	failure->status = SetuStatusUnmapped;
	setu_report(what.UTF8String, failure);
}

/* How long a call answered Pending waits before it calls again: 0.5 ms,
 * doubling to 4 ms. The host compiles meanwhile on a processor whose guest
 * waits, which this thread's sleep may be. */
static void wait_pending(unsigned waits)
{
	usleep(waits < 3 ? 500u << waits : 4000u);
}

uint32_t setu_gate_call(SetuGate *gate, uint32_t operation, const void *request, size_t request_bytes,
			 void *response, size_t response_bytes, SetuSpans spans, SetuFailure *failure)
{
	SetuFailure unread;
	failure = failure ? failure : &unread;
	volatile SetuGateCall call;
	unsigned denials = 0;
	unsigned unreads = 0;
	unsigned tries = 0;
	unsigned waits = 0;
	bool again;
	do {
		if (++tries > MAX_UNMAPPED) {
			report_unreachable(operation, spans, failure);
			return failure->status;
		}
		touch(setu_span(response, response_bytes), true);
		for (size_t i = 0; i < spans.read_count; i++) {
			touch(spans.reads[i], false);
		}
		for (size_t i = 0; i < spans.write_count; i++) {
			touch(spans.writes[i], true);
		}
		/* The record itself, which the service reads first. */
		touch(setu_span((const void *)&call, sizeof(call)), true);
		call = (SetuGateCall){
			.operation = operation,
			.status = SetuStatusClosed,
			.request = setu_span(request, request_bytes),
			.response = setu_span(response, response_bytes),
			.reason = setu_span(failure->reason, sizeof(failure->reason) - 1),
		};
		/* The store runs the call: `call` holds its answer at the next instruction. */
		gate->page[SETU_GATE_CALL / sizeof(uint64_t)] = (uint64_t)&call;
		/* Still closed: the service never reached the record, and the gate says why. */
		failure->fault = call.status == SetuStatusClosed ? gate->page[SETU_GATE_FAULT / sizeof(uint64_t)] : 0;
		/* Not ready: nothing of the call took effect, and a wait is no try
		 * at mapping its memory. */
		if (call.status == SetuStatusPending) {
			tries--;
			wait_pending(waits++);
		}
		/* The pager can take back the stack's page after the record is written. */
		again = call.status == SetuStatusUnmapped || call.status == SetuStatusPending ||
			(failure->fault == SETU_GATE_FAULT_DENIED && ++denials < 16);
		/* Still closed with no reason and no fault: the service never wrote
		 * the record. The gate keeps one fault per connection, so another
		 * thread's call can clear the fault of a record the service could
		 * not read before this thread reads it. A record the service did not
		 * read ran nothing: make the call again. */
		if (!again && call.status == SetuStatusClosed && call.reason_length == 0 && failure->fault == 0 &&
		    ++unreads < MAX_UNREAD) {
			again = true;
		}
	} while (again);
	failure->status = call.status;
	size_t length = call.reason_length < sizeof(failure->reason) ? call.reason_length : sizeof(failure->reason) - 1;
	failure->reason[call.status == SetuStatusOk ? 0 : length] = 0;
	/* A call the service never read has no reason of its own: name the
	 * operation and the gate's fault, and say so once. */
	if (call.status == SetuStatusClosed && length == 0) {
		snprintf(failure->reason, sizeof(failure->reason), "operation %u did not reach the device: gate fault %llu",
			 operation, failure->fault);
		if (operation != SetuOperationReport) {
			setu_report("a gate call", failure);
		}
	}
	return call.status;
}

NSError *setu_error(NSString *domain, NSInteger code, const SetuFailure *failure)
{
	NSString *key = NSLocalizedDescriptionKey;
	NSString *reason = [NSString stringWithUTF8String:failure->reason];
	NSDictionary *information = [NSDictionary dictionaryWithObjects:&reason forKeys:&key count:1];
	return [NSError errorWithDomain:domain code:code userInfo:information];
}

static SetuGate *_Atomic reporting;

void setu_report_to(SetuGate *gate)
{
	reporting = gate;
}

void setu_report(const char *what, const SetuFailure *failure)
{
	static os_unfair_lock lock = OS_UNFAIR_LOCK_INIT;
	static NSMutableDictionary *reported;
	NSString *message = [NSString stringWithFormat:@"%s: status %u, gate fault %llu: %s", what, failure->status,
						       failure->fault, failure->reason];
	os_unfair_lock_lock(&lock);
	reported = reported ?: [NSMutableDictionary dictionary];
	bool first = [reported objectForKey:message] == nil;
	[reported setObject:message forKey:message];
	os_unfair_lock_unlock(&lock);
	if (first) {
		NSLog(@"SetuGPU: %@", message);
		SetuGate *gate = reporting;
		if (gate) {
			/* The host's log names the process each report came from. */
			NSString *named = [NSString stringWithFormat:@"%s[%d] %@", getprogname(), getpid(), message];
			SetuReportRequest request = {.text = setu_span(named.UTF8String, strlen(named.UTF8String))};
			SetuEmpty empty;
			/* The text is a span the call reads, so its pages are mapped first. */
			SetuSpans spans = {.reads = &request.text, .read_count = 1};
			SETU_CALL_SPANS(gate, Report, &request, &empty, spans, NULL);
		}
	}
}

static void *reserve(SetuStream *stream, size_t bytes)
{
	if (stream->capacity - stream->length < bytes) {
		size_t capacity = stream->capacity ? stream->capacity : 4096;
		/* A stream past half the address space is a corrupt size. Either
		 * stop is named first, in the system log and the host's. */
		if (bytes > SIZE_MAX / 4 - stream->length) {
			SetuFailure failure = {.status = SetuStatusOutOfMemory, .reason = "the size is out of range"};
			setu_report("a command stream entry", &failure);
			abort();
		}
		while (capacity - stream->length < bytes) {
			capacity *= 2;
		}
		uint8_t *grown = realloc(stream->bytes, capacity);
		if (!grown) {
			SetuFailure failure = {.status = SetuStatusOutOfMemory, .reason = "out of memory"};
			setu_report("a command stream's growth", &failure);
			abort();
		}
		stream->bytes = grown;
		stream->capacity = capacity;
	}
	void *at = stream->bytes + stream->length;
	stream->length += bytes;
	return at;
}

void setu_stream_entry(SetuStream *stream, uint32_t code, const void *record, size_t record_bytes,
			const void *data, size_t data_bytes)
{
	size_t length = record_bytes + data_bytes;
	size_t padded = (length + 7) & ~(size_t)7;
	uint8_t *entry = reserve(stream, sizeof(SetuCommandHeader) + padded);
	*(SetuCommandHeader *)entry = (SetuCommandHeader){.code = code, .length = (uint32_t)length};
	entry += sizeof(SetuCommandHeader);
	if (record_bytes) {
		memcpy(entry, record, record_bytes);
	}
	if (data_bytes) {
		memcpy(entry + record_bytes, data, data_bytes);
	}
	memset(entry + length, 0, padded - length);
}

void setu_stream_append(SetuStream *stream, const SetuStream *other)
{
	if (other->length) {
		memcpy(reserve(stream, other->length), other->bytes, other->length);
	}
}

void setu_stream_free(SetuStream *stream)
{
	free(stream->bytes);
	*stream = (SetuStream){0};
}
