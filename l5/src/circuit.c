#include "circuit.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void die(const char *message) {
    fprintf(stderr, "%s\n", message);
    exit(1);
}

static NameList *name_list_reverse(NameList *list) {
    NameList *previous = NULL;

    while (list != NULL) {
        NameList *next = list->next;
        list->next = previous;
        previous = list;
        list = next;
    }

    return previous;
}

static void add_name_list(Vector *vector, NameList *list) {
    list = name_list_reverse(list);

    while (list != NULL) {
        NameList *next = list->next;
        vector_push_back(vector, &list->name);
        free(list);
        list = next;
    }
}

void circuit_init(Circuit *circuit) {
    memset(circuit, 0, sizeof(*circuit));

    vector_init(&circuit->gates, sizeof(Gate));
    vector_init(&circuit->inputs, sizeof(char *));
    vector_init(&circuit->outputs, sizeof(char *));
    vector_init(&circuit->wires, sizeof(char *));
}

Circuit *circuit_new(char *name) {
    Circuit *circuit = malloc(sizeof(*circuit));
    if (circuit == NULL)
        die("out of memory");

    circuit_init(circuit);
    circuit->name = name;
    return circuit;
}

void circuit_free(Circuit *circuit) {
    free(circuit->name);

    Gate *gates = circuit->gates.items;
    for (size_t i = 0; i < circuit->gates.count; i++) {
        free(gates[i].name);
        name_list_free(gates[i].ports);
    }
    vector_free(&circuit->gates);

    char **inputs = circuit->inputs.items;
    for (size_t i = 0; i < circuit->inputs.count; i++)
        free(inputs[i]);
    vector_free(&circuit->inputs);

    char **outputs = circuit->outputs.items;
    for (size_t i = 0; i < circuit->outputs.count; i++)
        free(outputs[i]);
    vector_free(&circuit->outputs);

    char **wires = circuit->wires.items;
    for (size_t i = 0; i < circuit->wires.count; i++)
        free(wires[i]);
    vector_free(&circuit->wires);

    circuit_init(circuit);
}

void circuit_set_name(Circuit *circuit, char *name) {
    free(circuit->name);
    circuit->name = name;
}

void circuit_add_inputs(Circuit *circuit, NameList *names) {
    add_name_list(&circuit->inputs, names);
}

void circuit_add_outputs(Circuit *circuit, NameList *names) {
    add_name_list(&circuit->outputs, names);
}

void circuit_add_wires(Circuit *circuit, NameList *names) {
    add_name_list(&circuit->wires, names);
}

Gate *circuit_add_gate(Circuit *circuit, GateType type, char *name,
                       NameList *ports) {
    Gate *gate = vector_push(&circuit->gates);
    gate->type = type;
    gate->name = name;
    gate->ports = name_list_reverse(ports);
    gate->level = -1;
    gate->is_output = 0;
    return gate;
}

NameList *name_list_prepend(NameList *list, char *name) {
    NameList *node = malloc(sizeof(*node));
    if (node == NULL)
        die("out of memory");

    node->name = name;
    node->next = list;
    return node;
}

void name_list_free(NameList *list) {
    while (list != NULL) {
        NameList *next = list->next;
        free(list->name);
        free(list);
        list = next;
    }
}

void circuit_print_summary(const Circuit *circuit) {
    size_t dffs = 0;
    const Gate *gates = circuit->gates.items;

    for (size_t i = 0; i < circuit->gates.count; i++) {
        if (gates[i].type == GATE_DFF)
            dffs++;
    }

    printf(
        "module %s: %zu gates, %zu inputs, %zu outputs, %zu wires, %zu dffs\n",
        circuit->name == NULL ? "<unnamed>" : circuit->name,
        circuit->gates.count, circuit->inputs.count, circuit->outputs.count,
        circuit->wires.count, dffs);
}

void design_init(Design *design) {
    memset(design, 0, sizeof(*design));
    vector_init(&design->modules, sizeof(Circuit *));
}

void design_free(Design *design) {
    Circuit **modules = design->modules.items;

    for (size_t i = 0; i < design->modules.count; i++) {
        circuit_free(modules[i]);
        free(modules[i]);
    }

    vector_free(&design->modules);
    design_init(design);
}

void design_add_module(Design *design, Circuit *module) {
    vector_push_back(&design->modules, &module);
}

void design_print_summary(const Design *design) {
    printf("design: %zu module%s\n", design->modules.count,
           design->modules.count == 1 ? "" : "s");

    Circuit **modules = design->modules.items;
    for (size_t i = 0; i < design->modules.count; i++)
        circuit_print_summary(modules[i]);
}
