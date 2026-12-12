#include "vector.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void die(const char *message) {
    fprintf(stderr, "%s\n", message);
    exit(1);
}

void vector_init(Vector *vector, size_t item_size) {
    vector->items = NULL;
    vector->count = 0;
    vector->capacity = 0;
    vector->item_size = item_size;
}

void vector_free(Vector *vector) {
    free(vector->items);
    vector->items = NULL;
    vector->count = 0;
    vector->capacity = 0;
}

void *vector_push(Vector *vector) {
    if (vector->count == vector->capacity) {
        size_t new_capacity = vector->capacity == 0 ? 16 : vector->capacity * 2;
        void *new_items =
            realloc(vector->items, new_capacity * vector->item_size);
        if (new_items == NULL)
            die("out of memory");

        vector->items = new_items;
        vector->capacity = new_capacity;
    }

    return (char *)vector->items + vector->count++ * vector->item_size;
}

void vector_push_back(Vector *vector, const void *item) {
    void *slot = vector_push(vector);
    memcpy(slot, item, vector->item_size);
}
