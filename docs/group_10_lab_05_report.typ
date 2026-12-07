#set page(
  paper: "us-letter",
  margin: (x: 1.4cm, y: 1.4cm),
  numbering: "1",
)
#set text(size: 10pt)
#set par(justify: true)

#align(center)[
  #text(size: 18pt, weight: "bold")[ECSE 318 - Lab 5] \
  #text(size: 12pt)[Group 10: Trevor Nichols, Pauls Olins, Cristian Sosa]
]

= Part 1

The program reads a circuit file, adds a BUF on every fanout branch, levelizes the
circuit, prints the number of gates on each level, and writes the circuit in the
intermediate file format. It is run as `lab5 <netlist.v> [intermediate file]`.

== Reading the circuit

- Lexer (`tokens.l`): the provided lexer, made reentrant. Names are copied with
  `strdup`, since `yytext` gets overwritten by the next token.
- Parser (`parse.y`): the provided grammar with actions added. Each gate line becomes a
  `Gate` with its type, name and port list (the output first, then the inputs).
- Netlist: after parsing, every input and gate becomes a node with a fanin and fanout
  list, like the record in Figure P2. The nodes are kept in an array, so a node's index
  is its number in the intermediate file. Fanin names are matched to nodes with a binary
  search on a sorted name list.

== Fanout buffers

`netlist_insert_fanout_buffers` counts the fanouts of every signal. Each gate input that
reads a signal with more than one fanout is changed to read a new `BUF_n`, and that BUF
gate is added. Flip-flop inputs count as branches, but primary outputs do not. In S27
four signals get buffers:

#table(
  columns: (auto, auto, auto),
  stroke: 0.5pt,
  [*Stem*], [*Fanouts*], [*Buffers*],
  [G14], [G8, G10], [`BUF_0`, `BUF_6`],
  [G8], [G15, G16], [`BUF_1`, `BUF_3`],
  [G12], [G15, G13], [`BUF_2`, `BUF_4`],
  [G11], [G10, G17, dff XG2 (G6)], [`BUF_5`, `BUF_7`, `BUF_8`],
)

This takes S27 from 13 gates to 22, or 26 nodes with the inputs.

== Levelization

Inputs and flip-flops are level 0 and everything else starts at `-1`.
`netlist_levelize` goes through the nodes with a queue. A node is added to the queue once
all of its fanins have a level, and its level is the highest fanin level plus one.
Flip-flop inputs are skipped, which breaks the feedback loops. If a node is still at
`-1` at the end, there is a loop without a flip-flop and the program prints an error.

The nodes are then sorted by level, so the intermediate file is in level order.

== Output

The program prints the number of gates on each level. If an output file is given, it
also writes the intermediate file. The first line has the number of gates, inputs,
outputs and flip-flops, then each gate is one line:

```text
GateType  Output  Level  #fanin fin1 ... finN  #fanout fout1 ... foutM  Name
```

Fanins and fanouts are gate numbers, and the name is the signal the gate drives (or
`BUF_n` for a buffer). The gate type codes are:

#table(
  columns: (auto, auto, auto, auto, auto, auto, auto, auto, auto, auto, auto),
  stroke: 0.5pt,
  [*Code*], [0], [1], [2], [3], [4], [5], [6], [7], [8], [9],
  [*Type*],
  [AND],
  [NAND],
  [OR],
  [NOR],
  [XOR],
  [XNOR],
  [BUF],
  [NOT],
  [DFF],
  [INPUT],
)

== Building and running

The repository has a Nix dev shell (`nix develop`) with gcc, make, bison and flex.

```sh
make -C l5 C=S27 run     # print the level counts
make -C l5 C=S27 lev     # also write l5/out/S27.lev
```

= Results

== S27

#table(
  columns: (auto, auto, 1fr),
  stroke: 0.5pt,
  [*Level*], [*Gates*], [*Nodes*],
  [0], [7], [G0, G1, G2, G3 (inputs), G5, G6, G7 (dffs)],
  [1], [2], [G14, G12],
  [2], [4], [`BUF_0`, `BUF_2`, `BUF_4`, `BUF_6`],
  [3], [2], [G8, G13],
  [4], [2], [`BUF_1`, `BUF_3`],
  [5], [2], [G15, G16],
  [6], [1], [G9],
  [7], [1], [G11],
  [8], [3], [`BUF_5`, `BUF_7`, `BUF_8`],
  [9], [2], [G10, G17],
)

Without the buffers G17 would be on level 6. The buffers on G14, G8 and G11 push it to
level 9.

```text
$ make -C l5 C=S27 lev
Level 0: 7 gates
Level 1: 2 gates
Level 2: 4 gates
Level 3: 2 gates
Level 4: 2 gates
Level 5: 2 gates
Level 6: 1 gates
Level 7: 1 gates
Level 8: 3 gates
Level 9: 2 gates
design: 1 module
module mymod: 22 gates, 4 inputs, 1 outputs, 12 wires, 3 dffs
```

The intermediate file for S27 (`l5/out/S27.lev`), which we checked by hand against
`S27.v`:

```text
26 4 1 3
9 0 0 0 1 7 G0
9 0 0 0 1 8 G1
9 0 0 0 1 14 G2
9 0 0 0 1 18 G3
8 0 0 1 24 1 20 G5
8 0 0 1 23 1 13 G6
8 0 0 1 14 1 8 G7
7 0 1 1 0 2 9 12 G14
3 0 1 2 6 1 2 10 11 G12
6 0 2 1 7 1 13 BUF_0
6 0 2 1 8 1 17 BUF_2
6 0 2 1 8 1 14 BUF_4
6 0 2 1 7 1 24 BUF_6
0 0 3 2 5 9 2 15 16 G8
3 0 3 2 11 2 1 6 G13
6 0 4 1 13 1 17 BUF_1
6 0 4 1 13 1 18 BUF_3
2 0 5 2 15 10 1 19 G15
2 0 5 2 16 3 1 19 G16
1 0 6 2 17 18 1 20 G9
3 0 7 2 19 4 3 21 22 23 G11
6 0 8 1 20 1 24 BUF_5
6 0 8 1 20 1 25 BUF_7
6 0 8 1 20 1 5 BUF_8
3 0 9 2 21 12 1 4 G10
7 1 9 1 22 0 G17
```

== S359 and S385

#table(
  columns: (auto, auto, auto, auto, auto, auto, auto, auto, auto),
  stroke: 0.5pt,
  [*Circuit*],
  [*Inputs*],
  [*Outputs*],
  [*DFFs*],
  [*Gates in file*],
  [*BUFs added*],
  [*Nodes*],
  [*Levels*],
  [*Run time*],

  [S27], [4], [1], [3], [13], [9], [26], [0 to 9], [0.09 s],
  [S359], [35], [320], [2016], [18113], [18072], [36220], [0 to 39], [0.37 s],
  [S385], [38], [304], [1426], [20679], [17715], [38432], [0 to 74], [0.39 s],
)

Run time is for `make lev`. The last 320 gates in `S359.v` (`XG17794` to `XG18113`) are
copies of gates already in the file, 32 NOTs and 288 flip-flops, so every output is
driven twice. Both copies are kept, so 640 lines in `S359.lev` have the output flag set
instead of 320.

Gates per level for S359:

```text
 0:  2051     10:   342     20:   288     30:   288
 1:  7020     11:   630     21:   288     31:   320
 2:  1782     12:   603     22:   288     32:   576
 3:  1215     13:   315     23:   864     33:   544
 4:  4032     14:   630     24:   576     34:   544
 5:  2880     15:   288     25:   576     35:   544
 6:  1760     16:   576     26:   576     36:   288
 7:   896     17:   576     27:   288     37:   288
 8:   635     18:   288     28:   288     38:   288
 9:  1125     19:   288     29:   288     39:   288
```

Gates per level for S385:

```text
 0:  1464     15:   812     30:   153     45:    18     60:     2
 1:  5670     16:   561     31:   137     46:    10     61:     3
 2:  1545     17:   831     32:   128     47:    10     62:     3
 3:  2359     18:   758     33:    96     48:     9     63:     1
 4:  1560     19:   884     34:    68     49:    10     64:     2
 5:  1503     20:   779     35:    58     50:    10     65:     2
 6:  1227     21:   681     36:    56     51:    10     66:     2
 7:  1289     22:  1124     37:    34     52:    10     67:     1
 8:  1307     23:  1006     38:    23     53:    10     68:     1
 9:  1588     24:   550     39:    22     54:     3     69:     1
10:  2129     25:   368     40:    25     55:     3     70:     1
11:  1742     26:   291     41:    25     56:     3     71:     1
12:  1907     27:   258     42:    13     57:     3     72:     1
13:  1906     28:   182     43:    20     58:     2     73:     1
14:   958     29:   180     44:    19     59:     2     74:     1
```

== Verification

S27 was checked by hand. `nix flake check` runs lab5 on all three circuits, and runs it
again under valgrind with a leak check. Both pass with no errors.

```text
circuit-tests> ==> levelizing circuits/S27.v with l5
circuit-tests> ==> levelizing circuits/S359.v with l5
circuit-tests> ==> levelizing circuits/S385.v with l5
lab5-valgrind> ==> valgrind: circuits/S27.v
lab5-valgrind> ==> valgrind: circuits/S359.v
lab5-valgrind> ==> valgrind: circuits/S385.v
```
