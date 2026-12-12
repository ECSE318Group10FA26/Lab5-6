#pragma once

#include <stddef.h>

typedef struct Vector {
    void *items;
    size_t count;
    size_t capacity;
    size_t item_size;
} Vector;

void vector_init(Vector *vector, size_t item_size);
void vector_free(Vector *vector);
void *vector_push(Vector *vector);
void vector_push_back(Vector *vector, const void *item);
