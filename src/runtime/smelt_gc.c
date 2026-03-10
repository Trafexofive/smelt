#include "smelt_runtime.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

// GC Object metadata - stored before each allocation
typedef struct gc_object {
    size_t size;
    int marked;
    struct gc_object* next;
} gc_object_t;

// GC State
static gc_object_t* gc_head = NULL;
static int gc_alloc_count = 0;
static int gc_collect_count = 0;

// Scope tracking for automatic root management
#define MAX_SCOPES 64
#define MAX_VARS_PER_SCOPE 256

typedef struct {
    void** vars;      // Array of variable pointers
    int var_count;    // Number of variables in this scope
} gc_scope_t;

static gc_scope_t gc_scopes[MAX_SCOPES];
static int gc_scope_depth = 0;

void smelt_gc_init(void) {
    gc_head = NULL;
    gc_alloc_count = 0;
    gc_collect_count = 0;
    gc_scope_depth = 0;
}

void* smelt_gc_alloc(size_t size) {
    // Allocate metadata + actual memory
    gc_object_t* obj = (gc_object_t*)malloc(sizeof(gc_object_t) + size);
    if (!obj) {
        return NULL;
    }
    
    obj->size = size;
    obj->marked = 0;
    obj->next = gc_head;
    gc_head = obj;
    gc_alloc_count++;
    
    // Return pointer to actual memory (after metadata)
    return (void*)(obj + 1);
}

void smelt_gc_scope_enter(void) {
    if (gc_scope_depth < MAX_SCOPES) {
        gc_scopes[gc_scope_depth].vars = (void**)malloc(sizeof(void*) * MAX_VARS_PER_SCOPE);
        gc_scopes[gc_scope_depth].var_count = 0;
        gc_scope_depth++;
    }
}

void smelt_gc_scope_exit(void) {
    if (gc_scope_depth > 0) {
        gc_scope_depth--;
        free(gc_scopes[gc_scope_depth].vars);
    }
}

void smelt_gc_register_var(void** var_ptr) {
    if (gc_scope_depth > 0 && gc_scopes[gc_scope_depth - 1].var_count < MAX_VARS_PER_SCOPE) {
        gc_scopes[gc_scope_depth - 1].vars[gc_scopes[gc_scope_depth - 1].var_count++] = var_ptr;
    }
}

// Get gc_object from user pointer
static gc_object_t* get_gc_object(void* ptr) {
    if (!ptr) return NULL;
    return ((gc_object_t*)ptr) - 1;
}

void smelt_gc_mark(void* ptr) {
    if (!ptr) return;
    
    gc_object_t* obj = get_gc_object(ptr);
    
    // Check if this is a valid GC object
    gc_object_t* current = gc_head;
    while (current) {
        if (current == obj) {
            if (!obj->marked) {
                obj->marked = 1;
            }
            return;
        }
        current = current->next;
    }
}

// Mark all variables in all scopes
static void smelt_gc_mark_roots(void) {
    for (int i = 0; i < gc_scope_depth; i++) {
        for (int j = 0; j < gc_scopes[i].var_count; j++) {
            void** var_ptr = gc_scopes[i].vars[j];
            if (var_ptr && *var_ptr) {
                smelt_gc_mark(*var_ptr);
            }
        }
    }
}

void smelt_gc_collect(void) {
    gc_collect_count++;
    
    // Mark phase: mark all roots from scopes
    smelt_gc_mark_roots();
    
    // Sweep phase: free unmarked objects
    gc_object_t** prev = &gc_head;
    gc_object_t* current = gc_head;
    
    while (current) {
        if (current->marked) {
            // Keep this object, reset mark for next collection
            current->marked = 0;
            prev = &current->next;
            current = current->next;
        } else {
            // Free this object
            gc_object_t* to_free = current;
            *prev = current->next;
            current = current->next;
            free(to_free);
            gc_alloc_count--;
        }
    }
}

void smelt_gc_free_all(void) {
    // Free all scope variables
    while (gc_scope_depth > 0) {
        smelt_gc_scope_exit();
    }
    
    // Free all GC objects
    gc_object_t* current = gc_head;
    while (current) {
        gc_object_t* next = current->next;
        free(current);
        current = next;
    }
    gc_head = NULL;
    gc_alloc_count = 0;
}

int smelt_gc_get_alloc_count(void) {
    return gc_alloc_count;
}

int smelt_gc_get_collect_count(void) {
    return gc_collect_count;
}

// Debug: print GC stats
void smelt_gc_stats(void) {
    printf("GC Stats:\n");
    printf("  Allocations: %d\n", gc_alloc_count);
    printf("  Collections: %d\n", gc_collect_count);
    printf("  Scope depth: %d\n", gc_scope_depth);
    
    // Count marked objects
    int marked = 0;
    gc_object_t* current = gc_head;
    while (current) {
        if (current->marked) marked++;
        current = current->next;
    }
    printf("  Marked objects: %d\n", marked);
}
