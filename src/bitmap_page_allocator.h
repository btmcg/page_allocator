// bitmap_page_allocator.h
#pragma once

#include <stdbool.h> // for bool
#include <stddef.h>  // for size_t

typedef struct PageAllocator PageAllocator;

PageAllocator* page_allocator_create(void* mem, size_t size);

void page_allocator_destroy(PageAllocator*);

// allocate single page
void* page_alloc(PageAllocator*);

// allocate multiple contiguous pages (useful for large buffers)
void* page_alloc_multiple(PageAllocator*, size_t num_pages);

// free allocated pages
void page_free(PageAllocator*, void* page);
void page_free_multiple(PageAllocator*, void* page, size_t num_pages);

size_t get_free_pages_count(PageAllocator const*);
size_t get_total_pages_count(PageAllocator const*);
bool is_page_allocated(PageAllocator const*, void* page);
bool is_page_num_allocated(PageAllocator const*, size_t page_num);

void page_allocator_info(PageAllocator const*);
size_t find_next_free_page(PageAllocator const*, size_t begin);
size_t find_next_free_contiguous_pages(PageAllocator const*, size_t begin, size_t num_contiguous);
