#ifndef SMELT_RUNTIME_GC_H
#define SMELT_RUNTIME_GC_H

#include <stddef.h>

// Initialize GC (call once at program start)
void smelt_gc_init(void);

// Allocate memory (GC-tracked)
void* smelt_gc_alloc(size_t size);

// Mark an object as reachable
void smelt_gc_mark(void* ptr);

// Run garbage collection
void smelt_gc_collect(void);

// Free all allocated memory (call at program exit)
void smelt_gc_free_all(void);

// Get allocation count (for debugging)
int smelt_gc_get_alloc_count(void);

#endif
