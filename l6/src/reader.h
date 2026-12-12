#pragma once

#include <stddef.h>

#include "lab6.h"

int netlist_load(const char *path, Netlist *netlist);
void netlist_free(Netlist *netlist);

int vectors_load(const char *path, size_t width, char ***vectors,
                 size_t *count);
void vectors_free(char **vectors, size_t count);
