# page_allocator

Three page allocators in C23. Each manages a memory region the caller supplies,
in 4 KiB pages.

| Allocator    | Header                           | Notes |
|--------------|----------------------------------|-------|
| Bitmap       | `bitmap_page_allocator.h`        | One bit per page. Allocates and frees single pages or runs of contiguous pages. |
| Free list    | `free_list_page_allocator.h`     | Singly linked list of free pages. Single-page allocate and free. |
| Buddy system | `buddy_system_page_allocator.h`  | Power-of-two blocks up to order 10, tracked with a split bitmap. Single-page allocate and free; allocation by size is a TODO. |

`src/main.c` is a small demo of the buddy allocator. The bitmap and free-list
demos are present in it as commented-out code.

## Build

Needs a C23 compiler and Meson.

    meson setup build
    ninja -C build
    ./build/page_allocator

## Status

There are no tests yet.

## Licence

BSD 2-Clause; see `LICENSE`.
