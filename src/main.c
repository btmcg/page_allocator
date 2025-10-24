#include "bitmap_page_allocator.h"
#include <stdlib.h>  // for malloc
#include <stdbool.h> // for bool
#include <stddef.h>  // for size_t
#include <stdio.h>   // for printf

int
main(int /*argc*/, char** /*argv*/)
{
    printf("hello, world\n");

    // User provides memory region to manage
    size_t memory_size = 1024 * 1000;
    // size_t memory_size = 8192;
    void* memory_region = malloc(memory_size);

    // Create allocator to manage that region
    PageAllocator* allocator = page_allocator_create(memory_region, memory_size);
    if (allocator == NULL) {
        return 1;
    }

    page_allocator_info(allocator);

    // size_t free_page = find_next_free_contiguous_pages(allocator, 0, 250);
    // printf("%zu\n", free_page);

    // Use it
    void* page1 = page_alloc(allocator);
    printf("page1=%p, is_page_allocated=%d\n", page1, is_page_allocated(allocator, page1));
    page_allocator_info(allocator);

    void* page2 = page_alloc(allocator);
    printf("page2=%p, is_page_allocated=%d\n", page2, is_page_allocated(allocator, page2));
    page_allocator_info(allocator);

    // page_free(allocator, page1);
    // page_allocator_info(allocator);

    // page_free(allocator, page2);
    // page_allocator_info(allocator);


    void* new_segment = page_alloc_multiple(allocator, 10);
    printf("new_segment=%p, is_page_allocated=%d\n", new_segment, is_page_allocated(allocator, new_segment));
    page_allocator_info(allocator);

    // page_free_multiple(allocator, new_segment, 5);
    // page_allocator_info(allocator);

    // Clean up when done
    // page_allocator_destroy(allocator);

    // free(memory_region);

    return 0;
}
