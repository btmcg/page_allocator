#include "bitmap_page_allocator.h"
#include <stdint.h>

struct PageAllocator
{
    uint64_t* bitmap;       // ptr to bitmap array
    void* memory_region;    // actual memory
    size_t total_pages;     // how many pages are in my region
    size_t free_pages;      // how many pages are currently free
    // size_t last_alloc_index;
};

PageAllocator*
page_allocator_create(void* mem, size_t size)
{
    return NULL;
}

void
page_allocator_destroy(PageAllocator*)
{}

// allocate single page
void*
page_alloc(PageAllocator*)
{
    return NULL;
}

// allocate multiple contiguous pages (useful for large buffers)
void*
page_alloc_multiple(PageAllocator*, size_t num_pages)
{
    return NULL;
}

// free allocated pages
void
page_free(PageAllocator*, void* page)
{}

void
page_free_multiple(PageAllocator*, void* page, size_t num_pages)
{}

size_t
get_free_pages_count(PageAllocator*)
{
    return 0;
}

size_t
get_total_pages_count(PageAllocator*)
{
    return 0;
}

bool
is_page_allocated(PageAllocator*, void* page)
{
    return false;
}
