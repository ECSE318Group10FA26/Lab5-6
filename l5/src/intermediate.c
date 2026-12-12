#include "intermediate.h"

#include <stdio.h>

int intermediate_write(const Netlist *netlist, const char *path) {
    FILE *out = fopen(path, "w");
    if (out == NULL) {
        perror(path);
        return 1;
    }

    fprintf(out, "%zu %zu %zu %zu\n", netlist->count, netlist->input_count,
            netlist->output_count, netlist->dff_count);

    for (size_t i = 0; i < netlist->count; i++) {
        const NetNode *node = &netlist->nodes[i];

        fprintf(out, "%d %d %d %zu", (int)node->type, node->is_output,
                node->level, node->fanin.count);

        size_t *fanin = node->fanin.items;
        for (size_t j = 0; j < node->fanin.count; j++)
            fprintf(out, " %zu", fanin[j]);

        fprintf(out, " %zu", node->fanout.count);

        size_t *fanout = node->fanout.items;
        for (size_t j = 0; j < node->fanout.count; j++)
            fprintf(out, " %zu", fanout[j]);

        fprintf(out, " %s\n", node->name);
    }

    if (fclose(out) != 0) {
        perror(path);
        return 1;
    }

    return 0;
}
