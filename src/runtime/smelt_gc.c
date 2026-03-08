#include "smelt_gc.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

// Simple arena allocator - tracks all allocations and frees at exit
#define MAX_ALLOCATIONS 10000

static void* gc_allocations[MAX_ALLOCATIONS];
static int gc_alloc_count = 0;
static int gc_initialized = 0;

void smelt_gc_init(void) {
    if (!gc_initialized) {
        gc_alloc_count = 0;
        gc_initialized = 1;
    }
}

void* smelt_gc_alloc(size_t size) {
    void* ptr = malloc(size);
    if (!ptr) {
        return NULL;
    }
    memset(ptr, 0, size);
    
    // Track the allocation
    if (gc_alloc_count < MAX_ALLOCATIONS) {
        gc_allocations[gc_alloc_count++] = ptr;
    }
    
    return ptr;
}

void smelt_gc_mark(void* ptr) {
    // No-op for arena allocator
    (void)ptr;
}

void smelt_gc_collect(void) {
    // No-op for arena allocator
}

void smelt_gc_free_all(void) {
    for (int i = 0; i < gc_alloc_count; i++) {
        if (gc_allocations[i]) {
            free(gc_allocations[i]);
            gc_allocations[i] = NULL;
        }
    }
    gc_alloc_count = 0;
    gc_initialized = 0;
}

int smelt_gc_get_alloc_count(void) {
    return gc_alloc_count;
}
