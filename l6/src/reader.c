#include "reader.h"

#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void netlist_free(Netlist *netlist) {
    if (netlist->gates != NULL) {
        for (size_t i = 0; i < netlist->ngates; i++) {
            free(netlist->gates[i].fanin);
            free(netlist->gates[i].fanout);
        }
    }

    free(netlist->gates);
    free(netlist->levels);
    free(netlist->input_indices);
    free(netlist->dff_indices);
    free(netlist->output_indices);
    memset(netlist, 0, sizeof(*netlist));
}

int netlist_load(const char *path, Netlist *netlist) {
    memset(netlist, 0, sizeof(*netlist));

    FILE *file = fopen(path, "r");
    if (file == NULL) {
        perror(path);
        return 1;
    }

    if (fscanf(file, "%zu %zu %zu %zu", &netlist->ngates, &netlist->ninputs,
               &netlist->noutputs, &netlist->ndffs) != 4) {
        fprintf(stderr, "%s: invalid intermediate file header\n", path);
        fclose(file);
        return 1;
    }

    if (netlist->ngates > (size_t)INT_MAX) {
        fprintf(stderr, "%s: too many gates\n", path);
        fclose(file);
        return 1;
    }

    netlist->dummy_gate = (int)netlist->ngates;
    netlist->gates = calloc(netlist->ngates + 1, sizeof(*netlist->gates));
    if (netlist->gates == NULL) {
        fprintf(stderr, "out of memory\n");
        fclose(file);
        return 1;
    }

    for (size_t i = 0; i < netlist->ngates; i++) {
        Gate *gate = &netlist->gates[i];
        int nfanin;
        int nfanout;

        if (fscanf(file, "%d %d %d %d", &gate->type, &gate->output,
                   &gate->level, &nfanin) != 4) {
            fprintf(stderr, "%s: invalid gate record\n", path);
            fclose(file);
            netlist_free(netlist);
            return 1;
        }

        if (nfanin < 0) {
            fprintf(stderr, "%s: invalid fanin count\n", path);
            fclose(file);
            netlist_free(netlist);
            return 1;
        }

        gate->nfanin = nfanin;
        if (nfanin > 0) {
            gate->fanin = malloc((size_t)nfanin * sizeof(*gate->fanin));
            if (gate->fanin == NULL) {
                fprintf(stderr, "out of memory\n");
                fclose(file);
                netlist_free(netlist);
                return 1;
            }
        }

        for (int j = 0; j < nfanin; j++) {
            if (fscanf(file, "%d", &gate->fanin[j]) != 1) {
                fprintf(stderr, "%s: invalid fanin list\n", path);
                fclose(file);
                netlist_free(netlist);
                return 1;
            }
        }

        if (fscanf(file, "%d", &nfanout) != 1 || nfanout < 0) {
            fprintf(stderr, "%s: invalid fanout count\n", path);
            fclose(file);
            netlist_free(netlist);
            return 1;
        }

        gate->nfanout = nfanout;
        if (nfanout > 0) {
            gate->fanout = malloc((size_t)nfanout * sizeof(*gate->fanout));
            if (gate->fanout == NULL) {
                fprintf(stderr, "out of memory\n");
                fclose(file);
                netlist_free(netlist);
                return 1;
            }
        }

        for (int j = 0; j < nfanout; j++) {
            if (fscanf(file, "%d", &gate->fanout[j]) != 1) {
                fprintf(stderr, "%s: invalid fanout list\n", path);
                fclose(file);
                netlist_free(netlist);
                return 1;
            }
        }

        if (fscanf(file, "%255s", gate->name) != 1) {
            fprintf(stderr, "%s: missing gate name\n", path);
            fclose(file);
            netlist_free(netlist);
            return 1;
        }

        gate->state = STATE_X;
        gate->sched = -1;

        if (gate->level > netlist->max_level)
            netlist->max_level = gate->level;
    }

    fclose(file);

    netlist->levels =
        malloc(((size_t)netlist->max_level + 1) * sizeof(*netlist->levels));
    netlist->input_indices =
        malloc(netlist->ngates * sizeof(*netlist->input_indices));
    netlist->dff_indices =
        malloc(netlist->ngates * sizeof(*netlist->dff_indices));
    netlist->output_indices =
        malloc(netlist->ngates * sizeof(*netlist->output_indices));

    if (netlist->levels == NULL || netlist->input_indices == NULL ||
        netlist->dff_indices == NULL || netlist->output_indices == NULL) {
        fprintf(stderr, "out of memory\n");
        netlist_free(netlist);
        return 1;
    }

    for (int level = 0; level <= netlist->max_level; level++)
        netlist->levels[level] = netlist->dummy_gate;

    for (size_t i = 0; i < netlist->ngates; i++) {
        Gate *gate = &netlist->gates[i];

        if (gate->type == GATE_INPUT) {
            netlist->input_indices[netlist->ninput_indices++] = (int)i;
        } else if (gate->type == GATE_DFF) {
            netlist->dff_indices[netlist->ndff_indices++] = (int)i;
        }

        if (gate->output)
            netlist->output_indices[netlist->noutput_indices++] = (int)i;
    }

    if (netlist->ninput_indices != netlist->ninputs) {
        fprintf(stderr, "%s: header says %zu inputs but found %zu\n", path,
                netlist->ninputs, netlist->ninput_indices);
        netlist_free(netlist);
        return 1;
    }

    if (netlist->ndff_indices != netlist->ndffs) {
        fprintf(stderr, "%s: header says %zu DFFs but found %zu\n", path,
                netlist->ndffs, netlist->ndff_indices);
        netlist_free(netlist);
        return 1;
    }

    return 0;
}

int vectors_load(const char *path, size_t width, char ***vectors,
                 size_t *count) {
    *vectors = NULL;
    *count = 0;

    FILE *file = fopen(path, "r");
    if (file == NULL) {
        perror(path);
        return 1;
    }

    char **items = NULL;
    size_t item_count = 0;
    size_t item_capacity = 0;
    char *line = NULL;
    size_t line_capacity = 0;

    while (getline(&line, &line_capacity, file) != -1) {
        size_t length = strlen(line);

        while (length > 0 &&
               (line[length - 1] == '\n' || line[length - 1] == '\r')) {
            line[--length] = '\0';
        }

        if (length == 0 || line[0] == '#' || (line[0] == '/' && line[1] == '/'))
            continue;

        if (length != width) {
            fprintf(stderr, "%s: expected %zu bits, got %zu\n", path, width,
                    length);
            free(line);
            vectors_free(items, item_count);
            fclose(file);
            return 1;
        }

        if (item_count == item_capacity) {
            size_t new_capacity = item_capacity == 0 ? 64 : item_capacity * 2;
            char **new_items =
                realloc(items, new_capacity * sizeof(*new_items));
            if (new_items == NULL) {
                fprintf(stderr, "out of memory\n");
                free(line);
                vectors_free(items, item_count);
                fclose(file);
                return 1;
            }
            items = new_items;
            item_capacity = new_capacity;
        }

        items[item_count] = strdup(line);
        if (items[item_count] == NULL) {
            fprintf(stderr, "out of memory\n");
            free(line);
            vectors_free(items, item_count);
            fclose(file);
            return 1;
        }
        item_count++;
    }

    free(line);
    fclose(file);

    *vectors = items;
    *count = item_count;
    return 0;
}

void vectors_free(char **vectors, size_t count) {
    for (size_t i = 0; i < count; i++)
        free(vectors[i]);
    free(vectors);
}
