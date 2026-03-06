#include "smelt_gc.h"
#include <stdlib.h>

void* smelt_gc_alloc(size_t size) {
    return malloc(size);
}
