// buddy_system_page_allocator.c
#include "buddy_system_page_allocator.h"
#include <stdlib.h>
#include <assert.h>
#include <stdint.h>
#include <stdio.h>

#define PAGE_SIZE       4096
#define BITS_PER_UINT64 64

static bool
is_power_2(size_t n)
{
    return (n != 0) && (n & (n - 1)) == 0;
}

// calc log2 of a power of 2
static int
log2_pow2(size_t n)
{
    int order = 0;
    while ((1ul << order) < n) {
        ++order;
    }
    return order;
}

// get block size for given order
static size_t
get_block_size(int order)
{
    return (1ul << order) * PAGE_SIZE;
}

// xor to find buddy address
static void*
find_buddy(void* addr, int order)
{
    return NULL;
}

// split a block into 2 buddies
static void
split_block(int order)
{
}

// merge with buddy
static void
merge_blocks(void* addr, int order)
{
}

BSAllocator*
bsa_create(void* mem, size_t size)
{
    if (!is_power_2(size)) {
        fprintf(stderr, "size must be a power of 2\n");
        return NULL;
    }

    BSAllocator* ba = malloc(sizeof(BSAllocator));
    if (!ba) {
        fprintf(stderr, "out of memory\n");
        return NULL;
    }
    ba->memory_region = mem;
    ba->total_pages = size / PAGE_SIZE;

    for (int i = 0; i <= MAX_ORDER; ++i) {
        ba->free_lists[i] = NULL;
    }

    // printf("log2_pow2(%zu)=%d\n", ba->total_pages, log2_pow2(ba->total_pages));
    // which order/free_list should this block belong to?
    int order = log2_pow2(ba->total_pages);
    ba->free_lists[order] = (BS_FreePage*)mem;

    return ba;
}

void
bsa_destroy(BSAllocator* ba)
{
    free(ba);
}

// allocate single page
void*
bsa_page_alloc(BSAllocator* ba)
{
    return NULL;
}

void
bsa_page_free(BSAllocator* ba, void* page)
{
}
