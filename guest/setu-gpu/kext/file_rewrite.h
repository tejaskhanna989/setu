/*
 * The steps of rewriting a file in place, in C without a library, so the
 * kext (files.cpp) and the host's tests (tests/file_rewrite.c) run the same
 * code. A failure names its step by the gate's `BUNDLE_STEP_` values.
 *
 * The kernel's vnode_open creates a file for O_CREAT but leaves an existing
 * one's length alone whatever O_TRUNC says: it is vn_open_auth alone, and
 * the open syscall (open1) is what sets the length to 0 after vn_open_auth
 * returns. So a rewrite sets the length itself, after the bytes: a shorter
 * file written over a longer one otherwise keeps the longer one's tail.
 *
 * The includer defines, over its file interface and before including this:
 *   setu_rewrite_open(file): opens or creates the file for writing
 *   setu_rewrite_write(file, bytes, offset, count, &left): writes `count`
 *     bytes at `offset`, `left` of them unwritten
 *   setu_rewrite_resize(file, length): sets the length
 *   setu_rewrite_sync(file): flushes the bytes and length to the disk
 *   setu_rewrite_close(file): closes what the open opened
 * each answering 0 or an errno, and SETU_REWRITE_SHORT, the errno a write
 * that left bytes unwritten without an error answers.
 */
#pragma once

#include <setu/gate.h>

/* The bytes written at a time. */
#define SETU_REWRITE_CHUNK (64 * 1024)

/*
 * Writes `length` bytes of `bytes` as the whole of `file`. On failure, answers
 * the errno and sets `step` to the step that failed; the file is then neither
 * the old content nor the new, and the next rewrite replaces it.
 */
static inline int
setu_rewrite(void *file, const unsigned char *bytes, unsigned long length, unsigned *step)
{
	*step = SETU_GATE_BUNDLE_STEP_OPEN;
	int error = setu_rewrite_open(file);
	if (error) {
		return error;
	}
	*step = SETU_GATE_BUNDLE_STEP_WRITE;
	for (unsigned long offset = 0; !error && offset < length;) {
		unsigned long rest = length - offset;
		int count = rest < SETU_REWRITE_CHUNK ? (int)rest : SETU_REWRITE_CHUNK;
		int left = 0;
		error = setu_rewrite_write(file, bytes + offset, offset, count, &left);
		if (!error && left != 0) {
			error = SETU_REWRITE_SHORT;
		}
		offset += (unsigned long)count;
	}
	if (!error) {
		*step = SETU_GATE_BUNDLE_STEP_LENGTH;
		error = setu_rewrite_resize(file, length);
	}
	if (!error) {
		*step = SETU_GATE_BUNDLE_STEP_SYNC;
		error = setu_rewrite_sync(file);
	}
	int closed = setu_rewrite_close(file);
	if (!error && closed) {
		*step = SETU_GATE_BUNDLE_STEP_CLOSE;
		error = closed;
	}
	return error;
}
