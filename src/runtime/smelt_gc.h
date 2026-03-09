#ifndef SMELT_RUNTIME_GC_H
#define SMELT_RUNTIME_GC_H

#include <stddef.h>

// Initialize GC (call once at program start)
void smelt_gc_init(void);

// Allocate memory (GC-tracked)
void* smelt_gc_alloc(size_t size);

// Scope management for automatic root tracking
void smelt_gc_scope_enter(void);
void smelt_gc_scope_exit(void);

// Register a variable pointer for GC tracking
void smelt_gc_register_var(void** var_ptr);

// Mark an object as reachable
void smelt_gc_mark(void* ptr);

// Run garbage collection
void smelt_gc_collect(void);

// Free all allocated memory (call at program exit)
void smelt_gc_free_all(void);

// Get allocation/collection count (for debugging)
int smelt_gc_get_alloc_count(void);
int smelt_gc_get_collect_count(void);

// Debug: print GC stats
void smelt_gc_stats(void);

#endif
