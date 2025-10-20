#include "bitmap_page_allocator.h"
#include <stdlib.h> // for malloc
#include <stdio.h>  // for printf

int
main(int /*argc*/, char** /*argv*/)
{
    printf("hello, world\n");

    // User provides memory region to manage
    size_t memory_size = 1024 * 1000;
    void* memory_region = malloc(memory_size);

    // Create allocator to manage that region
    PageAllocator* allocator = page_allocator_create(memory_region, memory_size);
    if (allocator == NULL) {
        return 1;
    }

    // Use it
    void* page1 = page_alloc(allocator);
    void* page2 = page_alloc(allocator);
    page_free(allocator, page1);

    // Clean up when done
    page_allocator_destroy(allocator);


    free(memory_region);

    return 0;
}
