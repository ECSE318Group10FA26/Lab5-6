#pragma once

#include <stddef.h>

typedef enum {
    GATE_AND = 0,
    GATE_NAND = 1,
    GATE_OR = 2,
    GATE_NOR = 3,
    GATE_XOR = 4,
    GATE_XNOR = 5,
    GATE_BUF = 6,
    GATE_NOT = 7,
    GATE_DFF = 8,
    GATE_INPUT = 9,
} GateType;

typedef enum {
    STATE_0 = 0,
    STATE_1 = 1,
    STATE_X = 2,
} LogicState;

typedef struct Gate {
    int type;
    int output;
    int level;
    int nfanin;
    int *fanin;
    int nfanout;
    int *fanout;
    char name[256];
    LogicState state;
    int sched;
} Gate;

typedef struct Netlist {
    Gate *gates;
    size_t ngates;
    size_t ninputs;
    size_t noutputs;
    size_t ndffs;
    int dummy_gate;
    int *levels;
    int max_level;
    int *input_indices;
    size_t ninput_indices;
    int *dff_indices;
    size_t ndff_indices;
    int *output_indices;
    size_t noutput_indices;
} Netlist;

typedef enum {
    MODE_SCAN,
    MODE_TABLE,
    MODE_BOTH,
} EvalMode;
