// bitmap_page_allocator.h
#pragma once

#include <stdbool.h> // for bool
#include <stddef.h>  // for size_t
#include <stdint.h>

typedef struct BMPA
{
    uint64_t* bitmap;    // ptr to bitmap array
    void* memory_region; // actual memory
    size_t total_pages;  // how many pages are in my region
    size_t free_pages;   // how many pages are currently free
    size_t last_alloc_index;
} BMPA;

typedef struct
{
    size_t page;
    size_t bitmap_num;
    size_t bit;
} BMPA_Location;


BMPA* bmpa_create(void* mem, size_t size);

void bmpa_destroy(BMPA*);

// allocate single page
void* bmpa_page_alloc(BMPA*);

// allocate multiple contiguous pages (useful for large buffers)
void* bmpa_page_alloc_multiple(BMPA*, size_t num_pages);

// free allocated pages
void bmpa_page_free(BMPA*, void* page);
void bmpa_page_free_multiple(BMPA*, void* page, size_t num_pages);

size_t bmpa_get_free_pages_count(BMPA const*);
size_t bmpa_get_total_pages_count(BMPA const*);
bool bmpa_is_page_allocated(BMPA const*, void* page);
bool bmpa_is_page_num_allocated(BMPA const*, size_t page_num);

void bmpa_info(BMPA const*);
size_t bmpa_find_next_free_page(BMPA const*, size_t begin);
size_t bmpa_find_next_free_contiguous_pages(BMPA const*, size_t begin, size_t num_contiguous);
