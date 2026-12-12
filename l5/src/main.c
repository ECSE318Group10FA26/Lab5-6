#include <stdio.h>
#include <stdlib.h>

#include "circuit.h"
#include "intermediate.h"
#include "lexer_helpers.h"
#include "netlist.h"
#include "parse.tab.h"

int yylex_init_extra(LexerState *user_defined, void **scanner);
int yylex_destroy(void *scanner);
void yyset_in(FILE *in_str, void *scanner);

static int parse_file(const char *path, ParseContext *ctx) {
    FILE *input = fopen(path, "r");
    if (input == NULL) {
        fprintf(stderr, "Could not open vhdl input file (%s)\n", path);
        return 1;
    }

    LexerState lexer_state = {0};
    void *scanner = NULL;
    if (yylex_init_extra(&lexer_state, &scanner) != 0) {
        fprintf(stderr, "Could not initialize scanner\n");
        fclose(input);
        return 1;
    }

    yyset_in(input, scanner);
    int status = yyparse(ctx, scanner);
    yylex_destroy(scanner);
    fclose(input);

    if (ctx->current_module != NULL) {
        circuit_free(ctx->current_module);
        free(ctx->current_module);
        ctx->current_module = NULL;
    }

    return status;
}

int main(int argc, char **argv) {
    const char *input = NULL;
    const char *output = NULL;

    for (int i = 1; i < argc; i++) {
        if (argv[i][0] == '-')
            continue;

        if (input == NULL) {
            input = argv[i];
        } else if (output == NULL) {
            output = argv[i];
        } else {
            fprintf(stderr, "too many input files\n");
            return 1;
        }
    }

    if (input == NULL) {
        fprintf(stderr, "usage: %s <netlist.v> [intermediate-file]\n", argv[0]);
        return 1;
    }

    Design design;
    design_init(&design);

    ParseContext ctx = {
        .design = &design,
        .current_module = NULL,
    };

    if (parse_file(input, &ctx) != 0) {
        design_free(&design);
        return 1;
    }

    if (output != NULL && design.modules.count != 1) {
        fprintf(stderr,
                "error: intermediate output requires exactly one module\n");
        design_free(&design);
        return 1;
    }

    Circuit **modules = design.modules.items;

    for (size_t i = 0; i < design.modules.count; i++) {
        Circuit *module = modules[i];

        if (netlist_insert_fanout_buffers(module) != 0) {
            design_free(&design);
            return 1;
        }

        Netlist netlist;
        if (netlist_build(module, &netlist) != 0) {
            design_free(&design);
            return 1;
        }

        if (netlist_levelize(&netlist) != 0) {
            netlist_free(&netlist);
            design_free(&design);
            return 1;
        }

        if (netlist_sort_by_level(&netlist) != 0) {
            netlist_free(&netlist);
            design_free(&design);
            return 1;
        }

        netlist_print_level_counts(&netlist);

        if (output != NULL && intermediate_write(&netlist, output) != 0) {
            netlist_free(&netlist);
            design_free(&design);
            return 1;
        }

        netlist_free(&netlist);
    }

    design_print_summary(&design);
    design_free(&design);
    return 0;
}
