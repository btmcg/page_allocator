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
    printf("FLPA(free_list=%p, memory_region=%p, total_pages=%zu, free_pages=%zu, total_free_size=%zu)\n",
            (void const*)&pa->free_list, pa->memory_region, pa->total_pages, pa->free_pages,
            pa->free_pages * PAGE_SIZE);
}

FLPA*
flpa_create(void* mem, size_t size)
{
    size_t pages_needed = size / PAGE_SIZE;
    if (size % PAGE_SIZE > 0) {
        ++pages_needed;
    }

    FLPA* pa = malloc(sizeof(FLPA));
    if (pa == NULL) {
        return NULL;
    }
    pa->memory_region = mem;
    pa->total_pages = pa->free_pages = pages_needed;

    // link all pages together by looping thru memory region, casting
    // each page to a FreePage* and then setting it's next pointer to
    // point to the following page.
    uint8_t* page = (uint8_t*)mem;
    FLPA_FreePage* free_page = (FLPA_FreePage*)page;
    pa->free_list = free_page;
    for (size_t i = 1; i < pages_needed; ++i) {
        page += PAGE_SIZE;
        FLPA_FreePage* new_page = (FLPA_FreePage*)page;
        free_page->next = new_page;
        free_page = new_page;
    }
    free_page->next = NULL;

    return pa;
}

void
flpa_destroy(FLPA* pa)
{
    free(pa);
}

// allocate single page
void*
flpa_page_alloc(FLPA* pa)
{
    if (pa->free_list == NULL) {
        // out of memory
        return NULL;
    }

    FLPA_FreePage* head = pa->free_list;
    pa->free_list = pa->free_list->next;
    --pa->free_pages;
    return head;
}

// allocate multiple contiguous pages (useful for large buffers)
// void*
// flpa_page_alloc_multiple(FLPA* pa, size_t num_pages)
// {
//     return NULL;
// }

// free allocated pages
void
flpa_page_free(FLPA* pa, void* page)
{
    if (!flpa_is_page_allocated(pa, page)) {
        // page is already free
        fprintf(stderr, "double free at %p\n", page);
        return;
    }
    FLPA_FreePage* free_page = page;
    free_page->next = pa->free_list;
    pa->free_list = free_page;
    ++pa->free_pages;
}

// void
// flpa_page_free_multiple(FLPA* pa, void* page, size_t num_pages)
// {
// }

size_t
flpa_get_free_pages_count(FLPA const* pa)
{
    return pa->free_pages;
}

size_t
flpa_get_total_pages_count(FLPA const* pa)
{
    return pa->total_pages;
}

bool
flpa_is_page_allocated(FLPA const* pa, void* page)
{
    FLPA_FreePage* free_page = pa->free_list;
    while (free_page != NULL) {
        if (free_page == page) {
            return false;
        }
        free_page = free_page->next;
    }

    return true;
}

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
