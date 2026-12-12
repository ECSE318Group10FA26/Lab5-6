#pragma once

#include <stddef.h>

#include "circuit.h"

typedef struct NetNode {
    const char *name;
    GateType type;
    Gate *gate; /* NULL for primary-input pseudo-gates */
    Vector fanin;
    Vector fanout;
    int level;
    int is_output;
    size_t indegree;
} NetNode;

typedef struct Netlist {
    NetNode *nodes;
    size_t count;
    size_t input_count;
    size_t output_count;
    size_t dff_count;
} Netlist;

int netlist_build(Circuit *circuit, Netlist *netlist);
void netlist_free(Netlist *netlist);

int netlist_insert_fanout_buffers(Circuit *circuit);
int netlist_levelize(Netlist *netlist);
int netlist_sort_by_level(Netlist *netlist);
void netlist_print_level_counts(const Netlist *netlist);
