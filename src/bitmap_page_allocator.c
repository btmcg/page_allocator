// bitmap_page_allocator.c
#include "bitmap_page_allocator.h"
#include <stdlib.h>
#include <assert.h>
#include <stdio.h>

#define PAGE_SIZE       4096
#define BITS_PER_UINT64 64

static void
bmpa_get_location_from_addr(BMPA const* pa, void* addr, BMPA_Location* loc)
{
    ptrdiff_t ptr_diff = (uint8_t*)addr - (uint8_t*)pa->memory_region;
    loc->page = ptr_diff / PAGE_SIZE;
    loc->bitmap_num = loc->page / BITS_PER_UINT64;
    loc->bit = loc->page % BITS_PER_UINT64;
}

static void
bmpa_get_location_from_page(size_t page_num, BMPA_Location* loc)
{
    loc->page = page_num;
    loc->bitmap_num = loc->page / BITS_PER_UINT64;
    loc->bit = loc->page % BITS_PER_UINT64;
}

// returns SIZE_MAX if none found or if error
size_t
bmpa_find_next_free_page(BMPA const* pa, size_t begin)
{
    // starting at begin, search for a free page, wrapping around to
    // page 0 once get_total_pages_count is hit. if we hit begin again,
    // then no free pages were found. otherwise, return first free page
    size_t total_pages = bmpa_get_total_pages_count(pa);
    if (total_pages == 0) {
        return SIZE_MAX;
    }

    if (begin >= total_pages) {
        begin = 0; // wrap begin if it's out of bounds
    }

    for (size_t i = 0; i < total_pages; ++i) {
        size_t cur_page = (begin + i) % total_pages;
        if (!bmpa_is_page_num_allocated(pa, cur_page)) {
            return cur_page;
        }
    }
    return SIZE_MAX; // no free pages
}

// returns SIZE_MAX if none found or if error
size_t
bmpa_find_next_free_contiguous_pages(BMPA const* pa, size_t begin, size_t num_contiguous)
{
    // perform 2 scans, 1 from begin to total_pages and another from 0
    // to begin
    size_t total_pages = bmpa_get_total_pages_count(pa);

    if (num_contiguous == 0) {
        return SIZE_MAX;
    }
    if (num_contiguous > total_pages) {
        return SIZE_MAX;
    }
    if (begin >= total_pages) {
        begin = 0;
    }

    size_t consecutive_count = 0;
    size_t run_start = SIZE_MAX;

    // scan 1: from begin to end of memory
    for (size_t p = begin; p < total_pages; ++p) {
        if (!bmpa_is_page_num_allocated(pa, p)) {
            if (consecutive_count == 0) {
                run_start = p;
            }
            ++consecutive_count;
            if (consecutive_count == num_contiguous) {
                return run_start;
            }
        } else {
            consecutive_count = 0;
            run_start = SIZE_MAX;
        }
    }

    // scan 2: from 0 to begin
    for (size_t p = 0; p < begin; ++p) {
        if (!bmpa_is_page_num_allocated(pa, p)) {
            if (consecutive_count == 0) {
                run_start = p;
            }
            ++consecutive_count;
            if (consecutive_count == num_contiguous) {
                return run_start;
            }
        } else {
            consecutive_count = 0;
            run_start = SIZE_MAX;
        }
    }

    return SIZE_MAX; // not found
}

void
bmpa_info(BMPA const* pa)
{
    printf("BMPA{memory_region=%p, total_pages=%zu, free_pages=%zu, last_alloc_index=%zu, total_free_size=%zu}\n",
            pa->memory_region, pa->total_pages, pa->free_pages, pa->last_alloc_index,
            pa->free_pages * PAGE_SIZE);
}

BMPA*
bmpa_create(void* mem, size_t size)
{
    size_t pages_needed = size / PAGE_SIZE;
    if (size % PAGE_SIZE > 0) {
        ++pages_needed;
    }

    size_t bitmaps_needed = pages_needed / BITS_PER_UINT64;
    if (pages_needed % BITS_PER_UINT64 > 0) {
        ++bitmaps_needed;
    }

    if (pages_needed == 0 || bitmaps_needed == 0) {
        fprintf(stderr, "memory size too small to create any pages\n");
        return NULL;
    }

    BMPA* pa = malloc(sizeof(BMPA));
    if (pa == NULL) {
        return NULL;
    }
    pa->bitmap = calloc(bitmaps_needed, sizeof(uint64_t));
    if (pa->bitmap == NULL) {
        free(pa);
        return NULL;
    }
    pa->memory_region = mem;
    pa->total_pages = pa->free_pages = pages_needed;
    pa->last_alloc_index = 0;
    return pa;
}

void
bmpa_destroy(BMPA* pa)
{
    free(pa->bitmap);
    free(pa);
}

// allocate single page
void*
bmpa_page_alloc(BMPA* pa)
{
    if (pa->free_pages == 0) {
        fprintf(stderr, "out of pages\n");
        return NULL;
    }

    size_t page_to_alloc = bmpa_find_next_free_page(pa, pa->last_alloc_index);
    if (page_to_alloc == SIZE_MAX) {
        fprintf(stderr, "out of pages (fragmentation?)\n");
        return NULL;
    }
    assert(page_to_alloc < bmpa_get_total_pages_count(pa));

    pa->last_alloc_index = page_to_alloc;
    --pa->free_pages;

    BMPA_Location loc;
    bmpa_get_location_from_page(page_to_alloc, &loc);
    pa->bitmap[loc.bitmap_num] |= (1ULL << loc.bit);
    return (uint8_t*)pa->memory_region + (PAGE_SIZE * page_to_alloc);
}

// allocate multiple contiguous pages (useful for large buffers)
void*
bmpa_page_alloc_multiple(BMPA* pa, size_t num_pages)
{
    if (pa->free_pages < num_pages) {
        fprintf(stderr, "not enough free pages\n");
        return NULL;
    }

    size_t page_to_alloc
            = bmpa_find_next_free_contiguous_pages(pa, pa->last_alloc_index, num_pages);
    if (page_to_alloc == SIZE_MAX) {
        fprintf(stderr, "not enough contiguous free pages\n");
        return NULL;
    }
    assert(page_to_alloc + num_pages <= pa->total_pages);

    pa->last_alloc_index = page_to_alloc;
    pa->free_pages -= num_pages;

    // set all the bit directly
    for (size_t i = 0; i < num_pages; ++i) {
        BMPA_Location loc;
        bmpa_get_location_from_page(page_to_alloc + i, &loc);
        pa->bitmap[loc.bitmap_num] |= (1ULL << loc.bit);
    }

    return (uint8_t*)pa->memory_region + (PAGE_SIZE * page_to_alloc);
}

// free allocated pages
void
bmpa_page_free(BMPA* pa, void* page)
{
    BMPA_Location loc;
    bmpa_get_location_from_addr(pa, page, &loc);

    // check if it's already free before incrementing count
    if (bmpa_is_page_num_allocated(pa, loc.page)) {
        ++pa->free_pages;
        pa->bitmap[loc.bitmap_num] &= ~(1ULL << loc.bit);
    } else {
        // warn about double free
        fprintf(stderr, "warning: double free or bad free of page %zu\n", loc.page);
    }
}

void
bmpa_page_free_multiple(BMPA* pa, void* page, size_t num_pages)
{
    for (size_t i = 0; i < num_pages; ++i) {
        bmpa_page_free(pa, (uint8_t*)page + (i * PAGE_SIZE));
    }
}

size_t
bmpa_get_free_pages_count(BMPA const* pa)
{
    return pa->free_pages;
}

size_t
bmpa_get_total_pages_count(BMPA const* pa)
{
    return pa->total_pages;
}

bool
bmpa_is_page_allocated(BMPA const* pa, void* page)
{
    BMPA_Location loc;
    bmpa_get_location_from_addr(pa, page, &loc);
    return (pa->bitmap[loc.bitmap_num] & (1ULL << loc.bit)) != 0;
}

bool
bmpa_is_page_num_allocated(BMPA const* pa, size_t page_num)
{
    if (page_num >= bmpa_get_total_pages_count(pa)) {
        return false;
    }

    BMPA_Location loc;
    bmpa_get_location_from_page(page_num, &loc);
    return (pa->bitmap[loc.bitmap_num] & (1ULL << loc.bit)) != 0;
}
