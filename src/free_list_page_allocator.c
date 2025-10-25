// free_list_page_allocator.c
#include "free_list_page_allocator.h"
#include <stdlib.h>
#include <assert.h>
#include <stdint.h>
#include <stdio.h>

#define PAGE_SIZE       4096
#define BITS_PER_UINT64 64

void
flpa_info(FLPA const* pa)
{
    printf("FLPA{}\n");
    // printf("FLPA{memory_region=%p, total_pages=%zu, free_pages=%zu, last_alloc_index=%zu, total_free_size=%zu}\n",
    //         pa->memory_region, pa->total_pages, pa->free_pages, pa->last_alloc_index,
    //         pa->free_pages * PAGE_SIZE);
}

FLPA*
flpa_create(void* mem, size_t size)
{
    return NULL;
    // size_t pages_needed = size / PAGE_SIZE;
    // if (size % PAGE_SIZE > 0) {
    //     ++pages_needed;
    // }

    // size_t bitmaps_needed = pages_needed / BITS_PER_UINT64;
    // if (pages_needed % BITS_PER_UINT64 > 0) {
    //     ++bitmaps_needed;
    // }

    // if (pages_needed == 0 || bitmaps_needed == 0) {
    //     fprintf(stderr, "memory size too small to create any pages\n");
    //     return NULL;
    // }

    // FLPA* pa = malloc(sizeof(FLPA));
    // if (pa == NULL) {
    //     return NULL;
    // }
    // pa->bitmap = calloc(bitmaps_needed, sizeof(uint64_t));
    // if (pa->bitmap == NULL) {
    //     free(pa);
    //     return NULL;
    // }
    // pa->memory_region = mem;
    // pa->total_pages = pa->free_pages = pages_needed;
    // pa->last_alloc_index = 0;
    // return pa;
}

void
flpa_destroy(FLPA* pa)
{
    // free(pa->bitmap);
    // free(pa);
}

// allocate single page
void*
flpa_page_alloc(FLPA* pa)
{
    return NULL;
    // if (pa->free_pages == 0) {
    //     fprintf(stderr, "out of pages\n");
    //     return NULL;
    // }

    // size_t page_to_alloc = find_next_free_page(pa, pa->last_alloc_index);
    // if (page_to_alloc == SIZE_MAX) {
    //     fprintf(stderr, "out of pages (fragmentation?)\n");
    //     return NULL;
    // }
    // assert(page_to_alloc < get_total_pages_count(pa));

    // pa->last_alloc_index = page_to_alloc;
    // --pa->free_pages;

    // Location loc;
    // get_location_from_page(page_to_alloc, &loc);
    // pa->bitmap[loc.bitmap_num] |= (1ULL << loc.bit);
    // return (uint8_t*)pa->memory_region + (PAGE_SIZE * page_to_alloc);
}

// allocate multiple contiguous pages (useful for large buffers)
void*
flpa_page_alloc_multiple(FLPA* pa, size_t num_pages)
{
    return NULL;
    // if (pa->free_pages < num_pages) {
    //     fprintf(stderr, "not enough free pages\n");
    //     return NULL;
    // }

    // size_t page_to_alloc = find_next_free_contiguous_pages(pa, pa->last_alloc_index, num_pages);
    // if (page_to_alloc == SIZE_MAX) {
    //     fprintf(stderr, "not enough contiguous free pages\n");
    //     return NULL;
    // }
    // assert(page_to_alloc + num_pages <= pa->total_pages);

    // pa->last_alloc_index = page_to_alloc;
    // pa->free_pages -= num_pages;

    // // set all the bit directly
    // for (size_t i = 0; i < num_pages; ++i) {
    //     Location loc;
    //     get_location_from_page(page_to_alloc + i, &loc);
    //     pa->bitmap[loc.bitmap_num] |= (1ULL << loc.bit);
    // }

    // return (uint8_t*)pa->memory_region + (PAGE_SIZE * page_to_alloc);
}

// free allocated pages
void
flpa_page_free(FLPA* pa, void* page)
{
    // Location loc;
    // get_location_from_addr(pa, page, &loc);

    // // check if it's already free before incrementing count
    // if (is_page_num_allocated(pa, loc.page)) {
    //     ++pa->free_pages;
    //     pa->bitmap[loc.bitmap_num] &= ~(1ULL << loc.bit);
    // } else {
    //     // warn about double free
    //     fprintf(stderr, "warning: double free or bad free of page %zu\n", loc.page);
    // }
}

void
flpa_page_free_multiple(FLPA* pa, void* page, size_t num_pages)
{
    // for (size_t i = 0; i < num_pages; ++i) {
    //     page_free(pa, (uint8_t*)page + (i * PAGE_SIZE));
    // }
}

// size_t
// get_free_pages_count(FLPA const* pa)
// {
//     return pa->free_pages;
// }

// size_t
// get_total_pages_count(FLPA const* pa)
// {
//     return pa->total_pages;
// }

// bool
// is_page_allocated(FLPA const* pa, void* page)
// {
//     Location loc;
//     get_location_from_addr(pa, page, &loc);
//     return (pa->bitmap[loc.bitmap_num] & (1ULL << loc.bit)) != 0;
// }

// bool
// is_page_num_allocated(FLPA const* pa, size_t page_num)
// {
//     if (page_num >= get_total_pages_count(pa)) {
//         return false;
//     }

//     Location loc;
//     get_location_from_page(page_num, &loc);
//     return (pa->bitmap[loc.bitmap_num] & (1ULL << loc.bit)) != 0;
// }
