#ifndef SMELT_RUNTIME_ARRAY_H
#define SMELT_RUNTIME_ARRAY_H

#include <stddef.h>

// Dynamic array structure
typedef struct {
    void* data;
    int length;
    int capacity;
    int element_size;
} smelt_array_t;

// Create a new array with initial capacity
void* smelt_array_new(int element_size, int initial_capacity);

// Free array (call explicitly or let GC handle it)
void smelt_array_free(void* arr);

// Get array length
int smelt_array_len(void* arr);

// Get element at index (returns int value directly for MVP)
int smelt_array_get(void* arr, int index);

// Set element at index (stores int value directly)
void smelt_array_set(void* arr, int index, int value);

// Push element to array (auto-resizes if needed) - stores value directly
void smelt_array_push(void* arr, int value);

// Pop element from array (returns value directly)
int smelt_array_pop(void* arr);

// Resize array capacity
void smelt_array_resize(void* arr, int new_capacity);

#endif
