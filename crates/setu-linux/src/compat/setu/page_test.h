/* SPDX-License-Identifier: GPL-2.0-or-later */
#ifndef SETU_PAGE_TEST_H
#define SETU_PAGE_TEST_H
/* A few real pages behind Linux's page allocator, for hosted tests of code that
 * needs struct pages. Pages are never reused. */
#include <linux/mm.h>
#include <setu/page.h>
#include <setu/test.h>

#ifndef SETU_TEST_PAGES
#define SETU_TEST_PAGES 8UL
#endif
#define SETU_TEST_PHYSICAL 0x36000000ULL

static u8 *setu_test_memory;
static u64 setu_test_physical[SETU_TEST_PAGES];
static size_t setu_test_used;

/* A run starts at a multiple of its size, as Linux's page allocator gives
 * one; the pages skipped to align it are never used. */
static int setu_test_validate_pages(void *context, u32 gfp, unsigned int order, bool atomic)
{
	(void)context;
	(void)gfp;
	(void)atomic;
	return ALIGN(setu_test_used, 1UL << order) + (1UL << order) <= SETU_TEST_PAGES ? 0 :
											   -ENOMEM;
}

static int setu_test_allocate_pages(void *context, u32 gfp, unsigned int order, bool atomic,
				     struct setu_linux_page_allocation *result)
{
	assert(!setu_test_validate_pages(context, gfp, order, atomic));
	size_t count = 1UL << order, first = ALIGN(setu_test_used, count);

	for (size_t i = 0; i < count; i++)
		setu_test_physical[first + i] = SETU_TEST_PHYSICAL + (u64)(first + i) * PAGE_SIZE;
	*result = (struct setu_linux_page_allocation){
		.pin = setu_test_physical + first,
		.cpu_base = setu_test_memory + first * PAGE_SIZE,
		.physical_pages = setu_test_physical + first,
		.page_count = count,
	};
	setu_test_used = first + count;
	return 0;
}

static void setu_test_release_pages(void *context, void *pin)
{
	(void)context;
	(void)pin;
}

static inline void setu_test_register_pages(void)
{
	size_t bytes = SETU_TEST_PAGES * PAGE_SIZE;

	setu_test_memory = aligned_alloc(bytes, bytes);
	assert(setu_test_memory);
	const struct setu_linux_page_reservation reservation = {
		.generation = 1,
		.physical_base = SETU_TEST_PHYSICAL,
		.cpu_base = setu_test_memory,
		.page_count = SETU_TEST_PAGES,
	};
	const struct setu_linux_page_ops pages = {
		.validate = setu_test_validate_pages,
		.allocate = setu_test_allocate_pages,
		.release = setu_test_release_pages,
	};
	assert(!setu_linux_page_catalog_register(&reservation, &pages, NULL));
}
#endif
