// main.c
#include "bitmap_page_allocator.h"
#include "free_list_page_allocator.h"
#include <stdlib.h>  // for malloc
#include <stdbool.h> // for bool
#include <stddef.h>  // for size_t
#include <stdio.h>   // for printf

int
main(int /*argc*/, char** /*argv*/)
{
    // // User provides memory region to manage
    // size_t memory_size = 1024 * 1000;
    // // size_t memory_size = 8192;
    // void* memory_region = malloc(memory_size);

    // // Create allocator to manage that region
    // BMPA* allocator = bmpa_create(memory_region, memory_size);
    // if (allocator == NULL) {
    //     return 1;
    // }

    // bmpa_info(allocator);

    // // size_t free_page = find_next_free_contiguous_pages(allocator, 0, 250);
    // // printf("%zu\n", free_page);

    // // Use it
    // void* page1 = bmpa_page_alloc(allocator);
    // printf("page1=%p, is_page_allocated=%d\n", page1, bmpa_is_page_allocated(allocator, page1));
    // bmpa_info(allocator);

    // void* page2 = bmpa_page_alloc(allocator);
    // printf("page2=%p, is_page_allocated=%d\n", page2, bmpa_is_page_allocated(allocator, page2));
    // bmpa_info(allocator);

    // // bmpa_page_free(allocator, page1);
    // // bmpa_info(allocator);

    // // bmpa_page_free(allocator, page2);
    // // bmpa_info(allocator);


    // void* new_segment = bmpa_page_alloc_multiple(allocator, 10);
    // printf("new_segment=%p, is_page_allocated=%d\n", new_segment, bmpa_is_page_allocated(allocator, new_segment));
    // bmpa_info(allocator);

    // bmpa_page_free_multiple(allocator, new_segment, 10);
    // bmpa_info(allocator);

    // // cleanup
    // bmpa_destroy(allocator);
    // free(memory_region);



    // User provides memory region to manage
    size_t memory_size = 1024 * 1000;
    // size_t memory_size = 8192;
    void* memory_region = malloc(memory_size);

    // Create allocator to manage that region
    FLPA* allocator = flpa_create(memory_region, memory_size);
    if (allocator == NULL) {
        return 1;
    }

    flpa_info(allocator);

    // // size_t free_page = find_next_free_contiguous_pages(allocator, 0, 250);
    // // printf("%zu\n", free_page);

    // Use it
    void* page1 = flpa_page_alloc(allocator);
    printf("page1=%p, is_page_allocated=%d\n", page1, flpa_is_page_allocated(allocator, page1));
    flpa_info(allocator);

    void* page2 = flpa_page_alloc(allocator);
    printf("page2=%p, is_page_allocated=%d\n", page2, flpa_is_page_allocated(allocator, page2));
    flpa_info(allocator);

    flpa_page_free(allocator, page1);
    flpa_info(allocator);
    printf("page1=%p, is_page_allocated=%d\n", page1, flpa_is_page_allocated(allocator, page1));
    flpa_page_free(allocator, page1);

    // // flpa_page_free(allocator, page2);
    // // flpa_info(allocator);


    // void* new_segment = flpa_page_alloc_multiple(allocator, 10);
    // printf("new_segment=%p, is_page_allocated=%d\n", new_segment, flpa_is_page_allocated(allocator, new_segment));
    // flpa_info(allocator);

    // flpa_page_free_multiple(allocator, new_segment, 10);
    // flpa_info(allocator);

    // // cleanup
    // flpa_destroy(allocator);
    // free(memory_region);










    return 0;
}
