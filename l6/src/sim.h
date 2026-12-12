#pragma once

#include <stddef.h>

#include "lab6.h"

double simulate(Netlist *netlist, char **vectors, size_t vector_count,
                EvalMode mode, int print_output);
