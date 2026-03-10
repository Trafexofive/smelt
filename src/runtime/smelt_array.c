#include "smelt_array.h"
#include "smelt_gc.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

void* smelt_array_new(int element_size, int initial_capacity) {
    if (element_size <= 0 || initial_capacity <= 0) {
        return NULL;
    }

    // Allocate array struct
    smelt_array_t* arr = (smelt_array_t*)smelt_gc_alloc(sizeof(smelt_array_t));
    if (!arr) {
        return NULL;
    }

    // Allocate data buffer
    arr->data = smelt_gc_alloc(element_size * initial_capacity);
    if (!arr->data) {
        return NULL;
    }

    arr->length = 0;
    arr->capacity = initial_capacity;
    arr->element_size = element_size;

    return (void*)arr;
}

void smelt_array_free(void* arr_ptr) {
    // GC handles memory, nothing to do here
    (void)arr_ptr;
}

int smelt_array_len(void* arr_ptr) {
    if (!arr_ptr) {
        return 0;
    }
    smelt_array_t* arr = (smelt_array_t*)arr_ptr;
    return arr->length;
}

int smelt_array_get(void* arr_ptr, int index) {
    if (!arr_ptr) {
        return 0;
    }
    smelt_array_t* arr = (smelt_array_t*)arr_ptr;
    if (index < 0 || index >= arr->length) {
        return 0;
    }

    char* data = (char*)arr->data;
    int* ptr = (int*)(data + (index * arr->element_size));
    return *ptr;
}

void smelt_array_set(void* arr_ptr, int index, int value) {
    if (!arr_ptr) {
        return;
    }
    smelt_array_t* arr = (smelt_array_t*)arr_ptr;
    if (index < 0 || index >= arr->length) {
        return;
    }

    char* data = (char*)arr->data;
    int* dest = (int*)(data + (index * arr->element_size));
    *dest = value;
}

void smelt_array_resize(void* arr_ptr, int new_capacity) {
    if (!arr_ptr || new_capacity <= ((smelt_array_t*)arr_ptr)->capacity) {
        return;
    }
    smelt_array_t* arr = (smelt_array_t*)arr_ptr;

    // Allocate new buffer
    void* new_data = smelt_gc_alloc(arr->element_size * new_capacity);
    if (!new_data) {
        return;
    }

    // Copy old data to new buffer
    memcpy(new_data, arr->data, arr->element_size * arr->length);

    // Update array
    arr->data = new_data;
    arr->capacity = new_capacity;
}

void smelt_array_push(void* arr_ptr, int value) {
    if (!arr_ptr) {
        return;
    }
    smelt_array_t* arr = (smelt_array_t*)arr_ptr;

    // Resize if needed
    if (arr->length >= arr->capacity) {
        smelt_array_resize(arr_ptr, arr->capacity * 2);
    }

    // Add element directly
    char* data = (char*)arr->data;
    int* dest = (int*)(data + (arr->length * arr->element_size));
    *dest = value;
    arr->length++;
}

int smelt_array_pop(void* arr_ptr) {
    if (!arr_ptr) {
        return 0;
    }
    smelt_array_t* arr = (smelt_array_t*)arr_ptr;

    if (arr->length <= 0) {
        return 0;
    }

    arr->length--;

    char* data = (char*)arr->data;
    int* src = (int*)(data + (arr->length * arr->element_size));
    return *src;
}
