// free_list_page_allocator.h
#pragma once

#include <stdbool.h> // for bool
#include <stddef.h>  // for size_t
#include <stdint.h>

typedef struct FLPA_FreePage
{
    struct FLPA_FreePage* next; // points to next free page
} FLPA_FreePage;

typedef struct FLPA
{
    FLPA_FreePage free_list; // head of the free list
    void* memory_region;     // start of managed memory
    size_t total_pages;      // how many pages are in my region
    size_t free_pages;       // how many pages are currently free
    size_t last_alloc_index;
} FLPA;

FLPA* flpa_create(void* mem, size_t size);

void flpa_destroy(FLPA*);

// allocate single page
void* flpa_page_alloc(FLPA*);

// allocate multiple contiguous pages (useful for large buffers)
void* flpa_page_alloc_multiple(FLPA*, size_t num_pages);

// free allocated pages
void flpa_page_free(FLPA*, void* page);
void flpa_page_free_multiple(FLPA*, void* page, size_t num_pages);

size_t flpa_get_free_pages_count(FLPA const*);
size_t flpa_get_total_pages_count(FLPA const*);
bool flpa_is_page_allocated(FLPA const*, void* page);
bool flpa_is_page_num_allocated(FLPA const*, size_t page_num);

void flpa_info(FLPA const*);
size_t flpa_find_next_free_page(FLPA const*, size_t begin);
size_t flpa_find_next_free_contiguous_pages(FLPA const*, size_t begin, size_t num_contiguous);
