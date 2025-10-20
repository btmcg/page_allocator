#include <stddef.h>

// initialize with a chunk of memory
void page_allocator_init(void* memory_pool, size_t pool_size);

// allocate single page
void* page_alloc(void);

// allocate multiple contiguous pages (useful for large buffers)
void* page_alloc_multiple(size_t num_pages);

// free allocated pages
void page_free(void* page);
void page_free_multiple(void* page, size_t num_pages);

size_t get_free_pages_count(void);
size_t get_total_pages_count(void);
bool is_page_allocated(void* page);
