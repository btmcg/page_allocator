// bitmap_page_allocator.c
#include "bitmap_page_allocator.h"
#include <stdlib.h>
#include <assert.h>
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

// returns SIZE_MAX if none found or if error
size_t
find_next_free_page(PageAllocator* pa, size_t begin)
{
    // starting at begin, search for a free page, wrapping around to
    // page 0 once get_total_pages_count is hit. if we hit begin again,
    // then no free pages were found. otherwise, return first free page
    size_t total_pages = get_total_pages_count(pa);
    if (begin >= total_pages) {
        return SIZE_MAX;
    }

    size_t end = begin - 1;
    if (begin == 0) {
        end = total_pages - 1;
    }
    size_t cur_page = begin;
    while (cur_page != end) {
        if (!is_page_num_allocated(pa, cur_page)) {
            break;
        }
        cur_page = (cur_page + 1) % total_pages;
    }

    if (cur_page == end) {
        return SIZE_MAX;
    }
    return cur_page;
}

// returns SIZE_MAX if none found or if error
size_t
find_next_free_contiguous_pages(PageAllocator* pa, size_t begin, size_t num_contiguous)
{
    // starting at begin, search for a free page, wrapping around to
    // page 0 once get_total_pages_count is hit. if we hit begin again,
    // then no free pages were found. otherwise, return first free page
    size_t total_pages = get_total_pages_count(pa);
    if (begin >= total_pages) {
        return SIZE_MAX;
    }
    if (num_contiguous > total_pages) {
        return SIZE_MAX;
    }

    size_t end = begin - 1;
    if (begin == 0) {
        end = total_pages - 1;
    }

    size_t cur_page = begin;
    while (cur_page != end) {
        size_t free_page = find_next_free_page(pa, cur_page);
        if (total_pages - free_page < num_contiguous) {
            cur_page = 0;
            continue;
        }
        bool found_pages = true;
        for (size_t i = 0; i < num_contiguous; ++i) {
            if (is_page_num_allocated(pa, cur_page + i)) {
                found_pages = false;
                break;
            }
        }

        if (found_pages) {
            break;
        }

        cur_page = (cur_page + 1) % total_pages;
    }

    if (cur_page == end) {
        return SIZE_MAX;
    }
    return cur_page;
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
page_allocator_destroy(PageAllocator* pa)
{
    free(pa->bitmap);
    free(pa);
}

// allocate single page
void*
page_alloc(PageAllocator* pa)
{
    if (pa->free_pages == 0) {
        fprintf(stderr, "out of pages\n");
        return NULL;
    }

    size_t page_to_alloc = find_next_free_page(pa, pa->last_alloc_index);
    assert(page_to_alloc != SIZE_MAX);
    assert(page_to_alloc < get_total_pages_count(pa));

    pa->last_alloc_index = page_to_alloc;
    --pa->free_pages;

    Location loc;
    get_location_from_page(page_to_alloc, &loc);
    pa->bitmap[loc.bitmap_num] |= (1ULL << loc.bit);
    return (uint8_t*)pa->memory_region + (PAGE_SIZE * page_to_alloc);
}

// allocate multiple contiguous pages (useful for large buffers)
void*
page_alloc_multiple(PageAllocator* pa, size_t num_pages)
{
    if (pa->free_pages < num_pages) {
        fprintf(stderr, "not enough contiguous free pages\n");
        return NULL;
    }

    size_t page_to_alloc = find_next_free_contiguous_pages(pa, pa->last_alloc_index, num_pages);
    assert(page_to_alloc != SIZE_MAX);
    assert(page_to_alloc < get_total_pages_count(pa));

    pa->last_alloc_index = page_to_alloc;
    void* first_page = page_alloc(pa);
    for (size_t i = 1; i < num_pages; ++i) {
        page_alloc(pa);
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
    pa->bitmap[loc.bitmap_num] |= (1ULL << loc.bit);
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
    return pa->bitmap[loc.bitmap_num] & (1ULL << loc.bit);
}

bool
is_page_num_allocated(PageAllocator* pa, size_t page_num)
{
    if (page_num > get_total_pages_count(pa)) {
        return false;
    }

    Location loc;
    get_location_from_page(page_num, &loc);
    return pa->bitmap[loc.bitmap_num] & (1ULL << loc.bit);
}
