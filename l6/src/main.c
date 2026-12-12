#include <stdio.h>
#include <string.h>

#include "reader.h"
#include "sim.h"

static int parse_mode(const char *text, EvalMode *mode) {
    if (strcmp(text, "scan") == 0) {
        *mode = MODE_SCAN;
        return 0;
    }

    if (strcmp(text, "table") == 0) {
        *mode = MODE_TABLE;
        return 0;
    }

    if (strcmp(text, "both") == 0) {
        *mode = MODE_BOTH;
        return 0;
    }

    return 1;
}

int main(int argc, char **argv) {
    if (argc != 4) {
        fprintf(
            stderr,
            "usage: %s <intermediate file> <vector file> <scan|table|both>\n",
            argv[0]);
        return 1;
    }

    EvalMode mode;
    if (parse_mode(argv[3], &mode) != 0) {
        fprintf(stderr, "unknown evaluation mode '%s'\n", argv[3]);
        return 1;
    }

    Netlist netlist;
    if (netlist_load(argv[1], &netlist) != 0)
        return 1;

    char **vectors = NULL;
    size_t vector_count = 0;
    if (vectors_load(argv[2], netlist.ninputs, &vectors, &vector_count) != 0) {
        netlist_free(&netlist);
        return 1;
    }

    if (mode == MODE_BOTH) {
        double scan_time =
            simulate(&netlist, vectors, vector_count, MODE_SCAN, 1);
        double table_time =
            simulate(&netlist, vectors, vector_count, MODE_TABLE, 1);

        fprintf(stderr, "CPU time (scan): %.6f s\n", scan_time);
        fprintf(stderr, "CPU time (table): %.6f s\n", table_time);
    } else {
        double elapsed = simulate(&netlist, vectors, vector_count, mode, 1);
        fprintf(stderr, "CPU time (%s): %.6f s\n",
                mode == MODE_SCAN ? "scan" : "table", elapsed);
    }

    vectors_free(vectors, vector_count);
    netlist_free(&netlist);
    return 0;
}
