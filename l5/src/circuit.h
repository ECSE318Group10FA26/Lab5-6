#pragma once

#include <stddef.h>

#include "vector.h"

typedef enum {
    GATE_AND,
    GATE_NAND,
    GATE_OR,
    GATE_NOR,
    GATE_XOR,
    GATE_XNOR,
    GATE_BUF,
    GATE_NOT,
    GATE_DFF,
    GATE_INPUT,
} GateType;

typedef struct NameList {
    char *name;
    struct NameList *next;
} NameList;

typedef struct Gate {
    GateType type;
    char *name;
    NameList *ports;
    int level;
    int is_output;
} Gate;

typedef struct Circuit {
    char *name;
    Vector gates;   /* Gate */
    Vector inputs;  /* char * */
    Vector outputs; /* char * */
    Vector wires;   /* char * */
} Circuit;

typedef struct Design {
    Vector modules; /* Circuit * */
} Design;

typedef struct ParseContext {
    Design *design;
    Circuit *current_module;
} ParseContext;

void circuit_init(Circuit *circuit);
Circuit *circuit_new(char *name);
void circuit_free(Circuit *circuit);

void design_init(Design *design);
void design_free(Design *design);
void design_add_module(Design *design, Circuit *module);

void circuit_set_name(Circuit *circuit, char *name);
void circuit_add_inputs(Circuit *circuit, NameList *names);
void circuit_add_outputs(Circuit *circuit, NameList *names);
void circuit_add_wires(Circuit *circuit, NameList *names);
Gate *circuit_add_gate(Circuit *circuit, GateType type, char *name,
                       NameList *ports);

NameList *name_list_prepend(NameList *list, char *name);
void name_list_free(NameList *list);

void circuit_print_summary(const Circuit *circuit);
void design_print_summary(const Design *design);
