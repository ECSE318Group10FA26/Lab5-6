#include "sim.h"

#include <stdio.h>
#include <time.h>

static const LogicState AND_TABLE[3][3] = {
    {STATE_0, STATE_0, STATE_0},
    {STATE_0, STATE_1, STATE_X},
    {STATE_0, STATE_X, STATE_X},
};

static const LogicState OR_TABLE[3][3] = {
    {STATE_0, STATE_1, STATE_X},
    {STATE_1, STATE_1, STATE_1},
    {STATE_X, STATE_1, STATE_X},
};

static const LogicState XOR_TABLE[3][3] = {
    {STATE_0, STATE_1, STATE_X},
    {STATE_1, STATE_0, STATE_X},
    {STATE_X, STATE_X, STATE_X},
};

static LogicState invert(LogicState state) {
    if (state == STATE_0)
        return STATE_1;
    if (state == STATE_1)
        return STATE_0;
    return STATE_X;
}

static LogicState state_of(const Netlist *netlist, int gate_index) {
    return netlist->gates[gate_index].state;
}

static LogicState evaluate_scan(const Netlist *netlist, const Gate *gate) {
    if (gate->nfanin == 0)
        return STATE_X;

    switch (gate->type) {
    case GATE_AND:
    case GATE_NAND: {
        int inverted = gate->type == GATE_NAND;
        int unknown = 0;

        for (int i = 0; i < gate->nfanin; i++) {
            LogicState value = state_of(netlist, gate->fanin[i]);
            if (value == STATE_0)
                return inverted ? STATE_1 : STATE_0;
            if (value == STATE_X)
                unknown = 1;
        }

        if (unknown)
            return STATE_X;
        return inverted ? STATE_0 : STATE_1;
    }

    case GATE_OR:
    case GATE_NOR: {
        int inverted = gate->type == GATE_NOR;
        int unknown = 0;

        for (int i = 0; i < gate->nfanin; i++) {
            LogicState value = state_of(netlist, gate->fanin[i]);
            if (value == STATE_1)
                return inverted ? STATE_0 : STATE_1;
            if (value == STATE_X)
                unknown = 1;
        }

        if (unknown)
            return STATE_X;
        return inverted ? STATE_1 : STATE_0;
    }

    case GATE_XOR:
    case GATE_XNOR: {
        LogicState value = STATE_0;

        for (int i = 0; i < gate->nfanin; i++) {
            LogicState input = state_of(netlist, gate->fanin[i]);
            if (input == STATE_X)
                return STATE_X;
            value = value == input ? STATE_0 : STATE_1;
        }

        return gate->type == GATE_XNOR ? invert(value) : value;
    }

    case GATE_BUF:
        return state_of(netlist, gate->fanin[0]);

    case GATE_NOT:
        return invert(state_of(netlist, gate->fanin[0]));

    default:
        return gate->state;
    }
}

static LogicState evaluate_table(const Netlist *netlist, const Gate *gate) {
    if (gate->nfanin == 0)
        return STATE_X;

    if (gate->type == GATE_BUF)
        return state_of(netlist, gate->fanin[0]);

    if (gate->type == GATE_NOT)
        return invert(state_of(netlist, gate->fanin[0]));

    const LogicState(*table)[3];

    switch (gate->type) {
    case GATE_AND:
    case GATE_NAND:
        table = AND_TABLE;
        break;
    case GATE_OR:
    case GATE_NOR:
        table = OR_TABLE;
        break;
    case GATE_XOR:
    case GATE_XNOR:
        table = XOR_TABLE;
        break;
    default:
        return gate->state;
    }

    LogicState value = state_of(netlist, gate->fanin[0]);

    for (int i = 1; i < gate->nfanin; i++)
        value = table[value][state_of(netlist, gate->fanin[i])];

    if (gate->type == GATE_NAND || gate->type == GATE_NOR ||
        gate->type == GATE_XNOR)
        return invert(value);

    return value;
}

static void schedule_gate(Netlist *netlist, int gate_index) {
    Gate *gate = &netlist->gates[gate_index];

    if (gate->sched != -1)
        return;

    gate->sched = netlist->levels[gate->level];
    netlist->levels[gate->level] = gate_index;
}

static void schedule_fanout(Netlist *netlist, int gate_index) {
    Gate *gate = &netlist->gates[gate_index];

    for (int i = 0; i < gate->nfanout; i++)
        schedule_gate(netlist, gate->fanout[i]);
}

static void process_levels(Netlist *netlist, EvalMode mode) {
    for (int level = 0; level <= netlist->max_level; level++) {
        int gate_index = netlist->levels[level];

        while (gate_index != netlist->dummy_gate) {
            Gate *gate = &netlist->gates[gate_index];
            int next = gate->sched;
            LogicState new_state = mode == MODE_SCAN
                                       ? evaluate_scan(netlist, gate)
                                       : evaluate_table(netlist, gate);

            if (new_state != gate->state) {
                gate->state = new_state;
                schedule_fanout(netlist, gate_index);
            }

            gate->sched = -1;
            gate_index = next;
        }

        netlist->levels[level] = netlist->dummy_gate;
    }
}

static LogicState input_state(char value) {
    switch (value) {
    case '0':
        return STATE_0;
    case '1':
        return STATE_1;
    default:
        return STATE_X;
    }
}

static char state_char(LogicState state) {
    if (state == STATE_0)
        return '0';
    if (state == STATE_1)
        return '1';
    return '4';
}

static void print_values(const Netlist *netlist, const int *indices,
                         size_t count, const char *label, int show_names) {
    printf("%-7s:", label);

    for (size_t i = 0; i < count; i++)
        putchar(state_char(netlist->gates[indices[i]].state));

    if (show_names) {
        printf(" // ");
        for (size_t i = 0; i < count; i++) {
            if (i != 0)
                printf(", ");
            printf("%s", netlist->gates[indices[i]].name);
        }
    }

    putchar('\n');
}

static void apply_inputs(Netlist *netlist, const char *vector) {
    for (size_t i = 0; i < netlist->ninput_indices; i++) {
        int gate_index = netlist->input_indices[i];
        Gate *gate = &netlist->gates[gate_index];
        LogicState value = input_state(vector[i]);

        if (gate->state != value) {
            gate->state = value;
            schedule_fanout(netlist, gate_index);
        }
    }
}

static void load_next_state(Netlist *netlist) {
    for (size_t i = 0; i < netlist->ndff_indices; i++) {
        int gate_index = netlist->dff_indices[i];
        Gate *gate = &netlist->gates[gate_index];
        LogicState next_state =
            gate->nfanin == 0 ? STATE_X : state_of(netlist, gate->fanin[0]);

        if (gate->state != next_state) {
            gate->state = next_state;
            schedule_fanout(netlist, gate_index);
        }
    }
}

double simulate(Netlist *netlist, char **vectors, size_t vector_count,
                EvalMode mode, int print_output) {
    for (size_t i = 0; i < netlist->ngates; i++) {
        netlist->gates[i].state = STATE_X;
        netlist->gates[i].sched = -1;
    }

    for (int level = 0; level <= netlist->max_level; level++)
        netlist->levels[level] = netlist->dummy_gate;

    clock_t start = clock();

    for (size_t vector_index = 0; vector_index < vector_count; vector_index++) {
        apply_inputs(netlist, vectors[vector_index]);
        process_levels(netlist, mode);

        if (print_output) {
            print_values(netlist, netlist->input_indices,
                         netlist->ninput_indices, "INPUT", vector_index == 0);
            print_values(netlist, netlist->dff_indices, netlist->ndff_indices,
                         "STATE", vector_index == 0);
            print_values(netlist, netlist->output_indices,
                         netlist->noutput_indices, "OUTPUT", vector_index == 0);
            putchar('\n');
        }

        load_next_state(netlist);
    }

    clock_t end = clock();
    return (double)(end - start) / (double)CLOCKS_PER_SEC;
}
