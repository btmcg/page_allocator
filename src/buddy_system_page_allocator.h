// buddy_system_page_allocator.h
#pragma once

#include <stdbool.h> // for bool
#include <stddef.h>  // for size_t
#include <stdint.h>

// max order supported for allocator
#define MAX_ORDER 10
#define PAGE_SIZE 4096

typedef struct BS_FreePage
{
    struct BS_FreePage* next; // points to next free page
} BS_FreePage;

typedef struct BSAllocator
{
    void* memory_region; // start of managed memory
    size_t total_pages;  // how many pages are in my region

    // array of free lists - one for each order
    // free_lists[0] = list of 1 page blocks
    // free_lists[1] = list of 2 page blocks
    // free_lists[2] = list of 4 page blocks
    // etc.
    BS_FreePage* free_lists[MAX_ORDER + 1];

    // binary tree that represents which blocks are fully free
    //  0 means block is fully free
    //  1 means block is free (if it's a leaf) or split and partially
    //      allocated if it's a parent
    uint8_t* split_bitmap;

    // max order for this specific allocator's memory region
    int max_order;
} BSAllocator;


BSAllocator* bsa_create(void* mem, size_t size);

void bsa_destroy(BSAllocator*);

// allocate single page
void* bsa_page_alloc(BSAllocator*);

// free allocated pages
void bsa_page_free(BSAllocator*, void* page);

// TODO
void* bsa_alloc_by_size(BSAllocator*, size_t bytes);


void bsa_info(BSAllocator const*);
