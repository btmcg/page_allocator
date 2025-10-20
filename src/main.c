#include "bitmap_page_allocator.h"
#include <stdio.h>

int
main(int argc, char* argv[])
{
    printf("hello, world\n");


    // user/program requests a page when needed
    void* page = page_alloc();
    if (page == NULL) {
        // handle allocation failure
        return 1;
    }

    // user uses the memory for whatever they need
    int* my_data = (int*)page;
    my_data[0] = 42;
    my_data[1] = 100;

    // when done, return page to allocator
    page_free(page);

    return 0;
}
