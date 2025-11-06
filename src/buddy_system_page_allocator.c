// buddy_system_page_allocator.c
#include "buddy_system_page_allocator.h"
#include <stdlib.h>
#include <assert.h>
#include <stdint.h>
#include <stdio.h>

#define PAGE_SIZE       4096
#define BITS_PER_UINT64 64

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

// get the page number (o to total_pages-1) from a page pointer
static size_t
get_page_num(BSAllocator* ba, void* page)
{
    return ((uintptr_t)page - (uintptr_t)ba->memory_region) / PAGE_SIZE;
}

static size_t
get_parent_index(size_t child_index)
{
    return (child_index - 1) / 2;
}

// get the bitmap index for a leaf node (a 1-page block)
static size_t
get_leaf_index(BSAllocator* ba, void* page)
{
    size_t page_num = get_page_num(ba, page);
    // the first (total_pages - 1) indices are for internal nodes
    // the leaves start right after that
    return (ba->total_pages - 1) + page_num;
}


// get the bitmap index for a node of any order
static size_t
get_node_index(BSAllocator* ba, void* page, int order)
{
    // 1. get the index of the *first leaf page* in this block
    size_t index = get_leaf_index(ba, page);

    // 2. ascend the tree 'order' times to get to the block's root
    int levels_to_ascend = order;
    while (levels_to_ascend > 0) {
        index = get_parent_index(index);
        --levels_to_ascend;
    }
    return index;
}

// the buddy of a block at address 'addr' of size 'size' is
static void*
find_buddy(BSAllocator* ba, void* addr, int order)
{
    // 1. calculate the size of the block in bytes
    size_t block_size_bytes = (1UL << order) * PAGE_SIZE;

    // 2. get the offset of 'addr' from the start of the whole region
    uintptr_t offset = (uintptr_t)addr - (uintptr_t)ba->memory_region;

    // 3. xor the offset with the block size to get the buddy's offset
    uintptr_t buddy_offset = offset ^ block_size_bytes;

    // 4. return the buddy's full address
    return (void*)((uintptr_t)ba->memory_region + buddy_offset);
}

// split a block into 2 buddies
static void
split_block(BSAllocator* ba, int order)
{
    if (order == 0) {
        return;
    }

    if (ba->free_lists[order] == NULL) {
        return;
    }

    BS_FreePage* block = ba->free_lists[order];
    ba->free_lists[order] = block->next;

    // 1. mark the parent block (of 'order') as split
    size_t parent_index = get_node_index(ba, block, order);
    ba->split_bitmap[parent_index] = 1;

    // calculate size of each half
    size_t half_size = (1UL << (order - 1)) * PAGE_SIZE;

    // first half stays at same address
    BS_FreePage* first_half = block;

    // second half is at address + half_size
    BS_FreePage* second_half = (BS_FreePage*)((uint8_t*)block + half_size);

    // 2. mark the two new children (of order-1) as free
    ba->split_bitmap[get_node_index(ba, first_half, order - 1)] = 0;
    ba->split_bitmap[get_node_index(ba, second_half, order - 1)] = 0;

    // add both halves to order - 1 list
    first_half->next = second_half;
    second_half->next = ba->free_lists[order - 1];
    ba->free_lists[order - 1] = first_half;
}

// helper to remove a specific block from a free list.
// this is O(n). a doubly-linked list would make it O(1)
static bool
list_remove(BS_FreePage** list_head, void* block_to_remove)
{
    BS_FreePage* cur = *list_head;
    BS_FreePage* prev = NULL;
    while (cur != NULL) {
        if (cur == block_to_remove) {
            if (prev == NULL) {
                *list_head = cur->next; // it was the head
            } else {
                prev->next = cur->next;
            }
            return true;
        }
        prev = cur;
        cur = cur->next;
    }
    return false; // not found
}

BSAllocator*
bsa_create(void* mem, size_t size)
{
    BSAllocator* ba = malloc(sizeof(BSAllocator));
    if (!ba) {
        fprintf(stderr, "out of memory\n");
        return NULL;
    }
    ba->memory_region = mem;

    for (int i = 0; i <= MAX_ORDER; ++i) {
        ba->free_lists[i] = NULL;
    }

    // find largest power of 2 that fits
    int total_pages = size / PAGE_SIZE;
    int order = log2_pow2(total_pages);
    int block_pages = 1UL << order;
    if (block_pages > total_pages) {
        --order; // too big, go down 1
        block_pages = 1UL << order;
    }
    // add block of block_pages, the rest is wasted

    ba->total_pages = block_pages;
    ba->max_order = order;

    // a full binary tree with 'total_pages' leaves has (2 * total_pages
    // - 1) nodes. we need one bit for each node
    size_t tree_nodes = (2 * ba->total_pages) - 1;

    // allocate memory for the bitmap, rounded up to the nearest byte.
    // calloc initializes all bits to 0 (free), which is perfect
    // instead, use the fast to code but wasteful alternative: allocate
    // a while byte for every node
    ba->split_bitmap = calloc(tree_nodes, sizeof(uint8_t));
    if (ba->split_bitmap == NULL) {
        fprintf(stderr, "out of memory for bitmap\n");
        free(ba);
        return NULL;
    }

    // the root node (the big block) is at index 0
    // since it's on the free list, it's bit is 0, which calloc did for
    // us

    // which order/free_list should this block belong to?
    ba->free_lists[order] = (BS_FreePage*)mem;
    ba->free_lists[order]->next = NULL;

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
    // we have a free page, take it
    if (ba->free_lists[0] != NULL) {
        BS_FreePage* page = ba->free_lists[0];
        ba->free_lists[0] = ba->free_lists[0]->next;

        // mark this page and all its parents as "split"
        size_t index = get_leaf_index(ba, page);
        while (true) {
            if (ba->split_bitmap[index] == 1) {
                // this parent is already marked as split (because it's
                // *other* child is allocated), so all ancestors above
                // it are also already split. we can stop
                break;
            }

            // mark this node as split
            ba->split_bitmap[index] = 1;

            if (index == 0) {
                // we just marked the root (index 0). we are done
                break;
            }

            // move up to the parent
            index = get_parent_index(index);
        }

        return page;
    }

    // no free pages, need to split a larger block
    // find the smallest order that has a free block
    for (int order = 1; order <= MAX_ORDER; ++order) {
        if (ba->free_lists[order] != NULL) {
            // split down to order 0
            while (order > 0) {
                split_block(ba, order);
                --order;
            }

            // now we should have a page in free_lists[0]
            BS_FreePage* page = ba->free_lists[0];
            ba->free_lists[0] = ba->free_lists[0]->next;

            // mark this page and all its parents as "split"
            size_t index = get_leaf_index(ba, page);
            while (true) {
                if (ba->split_bitmap[index] == 1) {
                    // this parent is already marked as split (because it's
                    // *other* child is allocated), so all ancestors above
                    // it are also already split. we can stop
                    break;
                }

                // mark this node as split
                ba->split_bitmap[index] = 1;

                if (index == 0) {
                    // we just marked the root (index 0). we are done
                    break;
                }

                // move up to the parent
                index = get_parent_index(index);
            }

            return page;
        }
    }

    return NULL;
}

void*
bsa_alloc_by_size(BSAllocator*, size_t)
{
    // TODO
    return NULL;
}

void
bsa_page_free(BSAllocator* ba, void* page)
{
    // we only alloc order 0, so we free order 0
    int order = 0;

    // get the bitmap index for this page
    size_t page_index = get_leaf_index(ba, page);

    // mark as being free in bitmap
    ba->split_bitmap[page_index] = 0;

    // loop: try to coalesce blocks upwards
    while (order < ba->max_order) {
        // 1. find buddy
        void* buddy = find_buddy(ba, page, order);

        // 2. check if buddy is free
        size_t buddy_index = get_node_index(ba, buddy, order);

        if (ba->split_bitmap[buddy_index] == 1) {
            // buddy is in use, stop merging
            break;
        }

        // 3. buddy is free. coalesce
        //      - remove the buddy from ba->free_lists[order]
        list_remove(&ba->free_lists[order], buddy);

        // 'page' becomes the new, larger block (pick the one with the
        // lower address)
        page = ((uintptr_t)page < (uintptr_t)buddy) ? page : buddy;

        //  get parent's bitmap index and mark it as free
        page_index = get_parent_index(page_index);
        ba->split_bitmap[page_index] = 0;

        // go up to the next order and repeat the loop
        ++order;
    }

    // 4. add the final (potentially merged) block to its free list
    BS_FreePage* free_block = (BS_FreePage*)page;
    free_block->next = ba->free_lists[order];
    ba->free_lists[order] = free_block;
}


void
bsa_info(BSAllocator const* ba)
{
    printf("BSAllocator(memory_region=%p,total_pages=%zu)\n", ba->memory_region, ba->total_pages);
}
