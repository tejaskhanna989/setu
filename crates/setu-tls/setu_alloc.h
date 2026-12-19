/* Fixed allocator ABI supplied by the actual Rust global allocator. */
#ifndef SETU_MBED_ALLOC_H
#define SETU_MBED_ALLOC_H
#include <stddef.h>
void *setu_mbedtls_calloc(size_t count,size_t size);
void setu_mbedtls_free(void *pointer);
#endif
