#include "netlist.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    const char *name;
    size_t index;
} NameIndex;

typedef struct {
    const char *name;
    size_t count;
    size_t next;
} FanoutCounter;

typedef struct {
    char *name;
    char *input;
} BufferSpec;

/* Helper functions */

static int name_index_compare(const void *left, const void *right) {
    const NameIndex *a = left;
    const NameIndex *b = right;
    return strcmp(a->name, b->name);
}

static int name_index_find(const NameIndex *indices, size_t count,
                           const char *name) {
    size_t low = 0;
    size_t high = count;

    while (low < high) {
        size_t middle = low + (high - low) / 2;
        int comparison = strcmp(name, indices[middle].name);

        if (comparison == 0)
            return (int)indices[middle].index;

        if (comparison < 0)
            high = middle;
        else
            low = middle + 1;
    }

    return -1;
}

static int fanout_counter_compare(const void *left, const void *right) {
    const FanoutCounter *a = left;
    const FanoutCounter *b = right;
    return strcmp(a->name, b->name);
}

static FanoutCounter *fanout_counter_find(FanoutCounter *counters, size_t count,
                                          const char *name) {
    size_t low = 0;
    size_t high = count;

    while (low < high) {
        size_t middle = low + (high - low) / 2;
        int comparison = strcmp(name, counters[middle].name);

        if (comparison == 0)
            return &counters[middle];

        if (comparison < 0)
            high = middle;
        else
            low = middle + 1;
    }

    return NULL;
}

static int is_output_name(const Circuit *circuit, const char *name) {
    char **outputs = circuit->outputs.items;

    for (size_t i = 0; i < circuit->outputs.count; i++) {
        if (strcmp(outputs[i], name) == 0)
            return 1;
    }

    return 0;
}

void netlist_free(Netlist *netlist) {
    if (netlist->nodes != NULL) {
        for (size_t i = 0; i < netlist->count; i++) {
            vector_free(&netlist->nodes[i].fanin);
            vector_free(&netlist->nodes[i].fanout);
        }
    }

    free(netlist->nodes);
    memset(netlist, 0, sizeof(*netlist));
}

/* Build netlist from parsed circuit */

int netlist_build(Circuit *circuit, Netlist *netlist) {
    // Allocate and assign trivial values
    const Gate *gates = circuit->gates.items;
    char **inputs = circuit->inputs.items;
    size_t node_count = circuit->inputs.count + circuit->gates.count;

    memset(netlist, 0, sizeof(*netlist));
    netlist->input_count = circuit->inputs.count;
    netlist->output_count = circuit->outputs.count;

    if (node_count == 0)
        return 0;

    netlist->nodes = calloc(node_count, sizeof(*netlist->nodes));
    NameIndex *indices = calloc(node_count, sizeof(*indices));
    if (netlist->nodes == NULL || indices == NULL) {
        fprintf(stderr, "out of memory\n");
        free(netlist->nodes);
        free(indices);
        memset(netlist, 0, sizeof(*netlist));
        return 1;
    }

    // Copy over inputs, gates

    netlist->count = node_count;

    size_t next_index = 0;

    for (size_t i = 0; i < circuit->inputs.count; i++) {
        NetNode *node = &netlist->nodes[next_index];
        node->name = inputs[i];
        node->type = GATE_INPUT;
        node->level = 0;
        node->is_output = is_output_name(circuit, inputs[i]);
        vector_init(&node->fanin, sizeof(size_t));
        vector_init(&node->fanout, sizeof(size_t));

        indices[next_index].name = node->name;
        indices[next_index].index = next_index;
        next_index++;
    }

    for (size_t i = 0; i < circuit->gates.count; i++) {
        const Gate *gate = &gates[i];
        NetNode *node = &netlist->nodes[next_index];
        node->name = gate->ports == NULL ? gate->name : gate->ports->name;
        node->type = gate->type;
        node->gate = (Gate *)gate;
        node->level = gate->type == GATE_DFF ? 0 : gate->level;
        node->is_output = is_output_name(circuit, node->name);
        vector_init(&node->fanin, sizeof(size_t));
        vector_init(&node->fanout, sizeof(size_t));

        if (gate->type == GATE_DFF)
            netlist->dff_count++;

        indices[next_index].name = node->name;
        indices[next_index].index = next_index;
        next_index++;
    }

    qsort(indices, node_count, sizeof(*indices), name_index_compare);

    // Assign all fanin and fanout

    for (size_t i = 0; i < circuit->gates.count; i++) {
        const Gate *gate = &gates[i];
        size_t node_index = circuit->inputs.count + i;
        NetNode *node = &netlist->nodes[node_index];

        for (NameList *port = gate->ports == NULL ? NULL : gate->ports->next;
             port != NULL; port = port->next) {
            int driver = name_index_find(indices, node_count, port->name);
            if (driver < 0) {
                fprintf(stderr, "unknown fanin '%s' for gate '%s'\n",
                        port->name, node->name);
                free(indices);
                netlist_free(netlist);
                return 1;
            }

            size_t *fanin = vector_push(&node->fanin);
            *fanin = (size_t)driver;

            size_t *fanout = vector_push(&netlist->nodes[driver].fanout);
            *fanout = node_index;
        }
    }

    free(indices);
    return 0;
}

int netlist_insert_fanout_buffers(Circuit *circuit) {
    Netlist netlist;
    if (netlist_build(circuit, &netlist) != 0)
        return 1;

    size_t counter_count = 0;
    for (size_t i = 0; i < netlist.count; i++) {
        if (netlist.nodes[i].fanout.count > 1)
            counter_count++;
    }

    if (counter_count == 0) {
        netlist_free(&netlist);
        return 0;
    }

    FanoutCounter *counters = calloc(counter_count, sizeof(*counters));
    if (counters == NULL) {
        fprintf(stderr, "out of memory\n");
        netlist_free(&netlist);
        return 1;
    }

    size_t counter_index = 0;
    for (size_t i = 0; i < netlist.count; i++) {
        if (netlist.nodes[i].fanout.count > 1) {
            counters[counter_index].name = netlist.nodes[i].name;
            counters[counter_index].count = netlist.nodes[i].fanout.count;
            counter_index++;
        }
    }

    qsort(counters, counter_count, sizeof(*counters), fanout_counter_compare);

    Vector buffers;
    vector_init(&buffers, sizeof(BufferSpec));

    size_t buffer_serial = 0;
    size_t original_gates = circuit->gates.count;

    for (size_t i = 0; i < original_gates; i++) {
        Gate *gate = &((Gate *)circuit->gates.items)[i];

        for (NameList *port = gate->ports == NULL ? NULL : gate->ports->next;
             port != NULL; port = port->next) {
            FanoutCounter *counter =
                fanout_counter_find(counters, counter_count, port->name);
            if (counter == NULL)
                continue;

            char buffer_name[32];
            snprintf(buffer_name, sizeof(buffer_name), "BUF_%zu",
                     buffer_serial++);

            BufferSpec *spec = vector_push(&buffers);
            spec->name = strdup(buffer_name);
            spec->input = strdup(port->name);

            free(port->name);
            port->name = strdup(buffer_name);
            counter->next++;
        }
    }

    for (size_t i = 0; i < buffers.count; i++) {
        BufferSpec *spec = &((BufferSpec *)buffers.items)[i];
        NameList *ports = NULL;
        ports = name_list_prepend(ports, strdup(spec->name));
        ports = name_list_prepend(ports, spec->input);
        circuit_add_gate(circuit, GATE_BUF, spec->name, ports);
    }

    vector_free(&buffers);
    free(counters);
    netlist_free(&netlist);
    return 0;
}

int netlist_levelize(Netlist *netlist) {
    if (netlist->count == 0)
        return 0;

    size_t *queue = malloc(netlist->count * sizeof(*queue));
    if (queue == NULL) {
        fprintf(stderr, "out of memory\n");
        return 1;
    }

    size_t head = 0;
    size_t tail = 0;

    for (size_t i = 0; i < netlist->count; i++) {
        NetNode *node = &netlist->nodes[i];
        node->indegree = 0;

        if (node->type == GATE_INPUT || node->type == GATE_DFF ||
            node->fanin.count == 0) {
            node->level = 0;
            queue[tail++] = i;
        } else {
            node->level = -1;
            node->indegree = node->fanin.count;
        }
    }

    while (head < tail) {
        size_t node_index = queue[head++];
        NetNode *node = &netlist->nodes[node_index];
        size_t *fanout = node->fanout.items;

        for (size_t i = 0; i < node->fanout.count; i++) {
            size_t next_index = fanout[i];
            NetNode *next = &netlist->nodes[next_index];

            if (next->type == GATE_DFF)
                continue;

            if (node->level + 1 > next->level)
                next->level = node->level + 1;

            if (next->indegree > 0)
                next->indegree--;

            if (next->indegree == 0)
                queue[tail++] = next_index;
        }
    }

    int result = 0;

    for (size_t i = 0; i < netlist->count; i++) {
        NetNode *node = &netlist->nodes[i];

        if (node->level < 0) {
            fprintf(stderr, "combinational cycle involving '%s'\n", node->name);
            result = 1;
        }

        if (node->gate != NULL)
            node->gate->level = node->level;
    }

    free(queue);
    return result;
}

int netlist_sort_by_level(Netlist *netlist) {
    if (netlist->count == 0)
        return 0;

    int max_level = -1;
    for (size_t i = 0; i < netlist->count; i++) {
        if (netlist->nodes[i].level < 0) {
            fprintf(stderr, "cannot sort unlevelized node '%s'\n",
                    netlist->nodes[i].name);
            return 1;
        }

        if (netlist->nodes[i].level > max_level)
            max_level = netlist->nodes[i].level;
    }

    size_t level_count = (size_t)max_level + 1;
    size_t *counts = calloc(level_count, sizeof(*counts));
    size_t *starts = calloc(level_count + 1, sizeof(*starts));
    size_t *cursors = calloc(level_count, sizeof(*cursors));
    size_t *old_to_new = malloc(netlist->count * sizeof(*old_to_new));
    NetNode *sorted = calloc(netlist->count, sizeof(*sorted));

    if (counts == NULL || starts == NULL || cursors == NULL ||
        old_to_new == NULL || sorted == NULL) {
        fprintf(stderr, "out of memory\n");
        free(counts);
        free(starts);
        free(cursors);
        free(old_to_new);
        free(sorted);
        return 1;
    }

    for (size_t i = 0; i < netlist->count; i++)
        counts[netlist->nodes[i].level]++;

    for (size_t level = 0; level < level_count; level++)
        starts[level + 1] = starts[level] + counts[level];

    memcpy(cursors, starts, level_count * sizeof(*cursors));

    for (size_t i = 0; i < netlist->count; i++) {
        int level = netlist->nodes[i].level;
        size_t new_index = cursors[level]++;
        sorted[new_index] = netlist->nodes[i];
        old_to_new[i] = new_index;
    }

    for (size_t i = 0; i < netlist->count; i++) {
        size_t *fanin = sorted[i].fanin.items;
        for (size_t j = 0; j < sorted[i].fanin.count; j++)
            fanin[j] = old_to_new[fanin[j]];

        size_t *fanout = sorted[i].fanout.items;
        for (size_t j = 0; j < sorted[i].fanout.count; j++)
            fanout[j] = old_to_new[fanout[j]];
    }

    free(netlist->nodes);
    netlist->nodes = sorted;

    free(counts);
    free(starts);
    free(cursors);
    free(old_to_new);
    return 0;
}

void netlist_print_level_counts(const Netlist *netlist) {
    int max_level = -1;

    for (size_t i = 0; i < netlist->count; i++) {
        if (netlist->nodes[i].level > max_level)
            max_level = netlist->nodes[i].level;
    }

    if (max_level < 0)
        return;

    size_t *counts = calloc((size_t)max_level + 1, sizeof(*counts));
    if (counts == NULL) {
        fprintf(stderr, "out of memory\n");
        return;
    }

    for (size_t i = 0; i < netlist->count; i++) {
        if (netlist->nodes[i].level >= 0)
            counts[netlist->nodes[i].level]++;
    }

    for (int level = 0; level <= max_level; level++)
        printf("Level %d: %zu gates\n", level, counts[level]);

    free(counts);
}
