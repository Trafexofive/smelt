#ifndef SMELT_RUNTIME_STR_H
#define SMELT_RUNTIME_STR_H

#include <stddef.h>

typedef struct {
    char* data;
    size_t len;
} smelt_str;

#endif
