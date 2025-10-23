#include "bitmap_page_allocator.h"
#include <stdlib.h>
#include <stdint.h>
#include <stdio.h>

#define PAGE_SIZE       4096
#define BITS_PER_UINT64 64

struct PageAllocator
{
    uint64_t* bitmap;    // ptr to bitmap array
    void* memory_region; // actual memory
    size_t total_pages;  // how many pages are in my region
    size_t free_pages;   // how many pages are currently free
    size_t last_alloc_index;
};

typedef struct
{
    size_t page;
    size_t bitmap_num;
    size_t bit;
} Location;

static void
get_location_from_addr(PageAllocator* pa, void* addr, Location* loc)
{
    ptrdiff_t ptr_diff = (uint8_t*)addr - (uint8_t*)pa->memory_region;

    if (ptr_diff == 0) {
        loc->page = 0;
    } else {
        loc->page = ptr_diff / 4096;
    }
    loc->bitmap_num = loc->page / BITS_PER_UINT64;
    loc->bit = loc->page % BITS_PER_UINT64;
}

static void
get_location_from_page(size_t page_num, Location* loc)
{
    loc->page = page_num;
    loc->bitmap_num = loc->page / BITS_PER_UINT64;
    loc->bit = loc->page % BITS_PER_UINT64;
}

void
page_allocator_info(PageAllocator* pa)
{
    printf("PageAllocator{memory_region=%p, total_pages=%zu, free_pages=%zu, last_alloc_index=%zu, total_free_size=%zu}\n",
            pa->memory_region, pa->total_pages, pa->free_pages, pa->last_alloc_index,
            pa->free_pages * PAGE_SIZE);
}

PageAllocator*
page_allocator_create(void* mem, size_t size)
{
    size_t pages_needed = size / PAGE_SIZE;
    if (size % PAGE_SIZE > 0) {
        ++pages_needed;
    }

    size_t bitmaps_needed = pages_needed / BITS_PER_UINT64;
    if (pages_needed % BITS_PER_UINT64 > 0) {
        ++bitmaps_needed;
    }
    PageAllocator* pa = malloc(sizeof(PageAllocator));
    pa->bitmap = calloc(bitmaps_needed, sizeof(uint64_t));
    pa->memory_region = mem;
    pa->total_pages = pa->free_pages = pages_needed;
    pa->last_alloc_index = SIZE_MAX;
    return pa;
}

void
page_allocator_destroy(PageAllocator* pa)
{
    free(pa->bitmap);
    free(pa);
}

// allocate single page
void*
page_alloc(PageAllocator* pa)
{
    // TODO: search for first free page and allocate it
    if (pa->free_pages == 0) {
        fprintf(stderr, "out of pages\n");
        return NULL;
    }

    size_t page_to_alloc = 0;
    if (pa->last_alloc_index == SIZE_MAX) {
        page_to_alloc = 0;
    } else {
        page_to_alloc = pa->last_alloc_index + 1;
    }
    ++pa->last_alloc_index;
    --pa->free_pages;

    Location loc;
    get_location_from_page(page_to_alloc, &loc);
    pa->bitmap[loc.bitmap_num] |= (1 << loc.bit);
    return (uint8_t*)pa->memory_region + (PAGE_SIZE * page_to_alloc);
}

// allocate multiple contiguous pages (useful for large buffers)
void*
page_alloc_multiple(PageAllocator* pa, size_t num_pages)
{
    // TODO: search for first area of contiguous num_pages pages
    if (pa->free_pages < num_pages) {
        fprintf(stderr, "not enough contiguous free pages\n");
        return NULL;
    }

    void* first_page = page_alloc(pa);

    int pages_to_alloc = num_pages - 1;

    while (pages_to_alloc > 0) {
        if (page_alloc(pa) == NULL) {
            fprintf(stderr, "something bad happened");
            return NULL;
        }
        --pages_to_alloc;
    }

    return first_page;
}

// free allocated pages
void
page_free(PageAllocator* pa, void* page)
{
    Location loc;
    get_location_from_addr(pa, page, &loc);

    ++pa->free_pages;
    pa->bitmap[loc.bitmap_num] |= (1 << loc.bit);
}

void
page_free_multiple(PageAllocator* pa, void* page, size_t num_pages)
{
    for (size_t i = 0; i < num_pages; ++i) {
        page_free(pa, (uint8_t*)page + (i * PAGE_SIZE));
    }
}

size_t
get_free_pages_count(PageAllocator* pa)
{
    return pa->free_pages;
}

size_t
get_total_pages_count(PageAllocator* pa)
{
    return pa->total_pages;
}

bool
is_page_allocated(PageAllocator* pa, void* page)
{
    Location loc;
    get_location_from_addr(pa, page, &loc);
    return pa->bitmap[loc.bitmap_num] & (1 << loc.bit);
}
