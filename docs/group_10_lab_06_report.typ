#set page(
  paper: "us-letter",
  margin: (x: 1.4cm, y: 1.4cm),
  numbering: "1",
)
#set text(size: 10pt)
#set par(justify: true)

#align(center)[
  #text(size: 18pt, weight: "bold")[ECSE 318 - Lab 6] \
  #text(size: 12pt)[Group 10: Trevor Nichols, Pauls Olins, Cristian Sosa]
]

= Design

The program reads the intermediate file from Lab 5 and a vector file, and simulates the
circuit with 3-valued logic (0, 1, X). It is run as
`lab6 <intermediate file> <vector file> <scan|table>`, where the last argument picks the
evaluate method.

== Reading the circuit

`netlist_load` reads the header and then one `Gate` record per line into an array. The
fanin and fanout lists are allocated with `malloc` for each gate. The array has one extra
gate at the end, and its index is stored in `dummy_gate`. Every gate starts with state X
and `sched = -1`. While reading, the program also finds `max_level` and keeps lists of
the inputs, flip-flops and outputs in file order, which is the order they are printed in.

The vector file has one line per clock cycle with one character per input. `0` and `1`
are read as is and anything else is X.

== Scheduling

`levels` has one entry per level (`max_level + 1` entries) and each one starts as
`dummy_gate`. The scheduled gates on a level form a linked list through the `sched`
field, and `dummy_gate` marks the end of the list.

`schedule_fanout(i)` goes through the fanouts of gate `i`. If a fanout has `sched == -1`
it is put at the head of the list for its level. Otherwise it is already scheduled and
nothing happens. A flip-flop can end up on the level 0 list when its D input changes, but
evaluate just returns its current state, so flip-flops only change when the next state is
loaded.

== Simulation loop

For each vector:

+ Set the inputs. If an input changed, schedule its fanouts.
+ Go through the levels from 0 to `max_level`. For each gate in the list, evaluate it, and
  if the value changed, store it and schedule its fanouts. Then set its `sched` back to
  `-1` and go to the next gate.
+ Print the inputs, the flip-flop states and the outputs. The values are printed as
  `0`, `1` or `4` (X), and the first vector also prints the signal names.
+ Load the next state: each flip-flop takes the value of its D input, and if it changed,
  its fanouts are scheduled for the next vector.

Figure P1 sets `sched` to 0 after a gate is evaluated. We set it back to -1 instead, since
`schedule_fanout` only adds gates with `sched == -1`, and with 0 a gate could never be
scheduled again on the next vector. Because a fanout is always on a higher level than its
gate, each gate is evaluated at most once per vector.

== Evaluate

*Input scanning* (`evaluate_scan`) follows the pseudocode in the assignment. For AND/NAND
the controlling value is 0 and for OR/NOR it is 1. The loop returns as soon as it sees the
controlling value. If it sees an X it keeps going, and if no input was controlling, the
result is X when any input was X. NAND and NOR invert the result. XOR/XNOR has no
controlling value, so it XORs the inputs and returns X if any input is X. BUF passes the
input through and NOT inverts it.

*Table lookup* (`evaluate_table`) uses 3x3 tables indexed by the state (0, 1, 2 = X):

#table(
  columns: 12,
  stroke: 0.5pt,
  align: center,
  table.cell(colspan: 4)[*AND*],
  table.cell(colspan: 4)[*OR*],
  table.cell(colspan: 4)[*XOR*],
  [], [*0*], [*1*], [*X*], [], [*0*], [*1*], [*X*], [], [*0*], [*1*], [*X*],
  [*0*], [0], [0], [0], [*0*], [0], [1], [X], [*0*], [0], [1], [X],
  [*1*], [0], [1], [X], [*1*], [1], [1], [1], [*1*], [1], [0], [X],
  [*X*], [0], [X], [X], [*X*], [X], [1], [X], [*X*], [X], [X], [X],
)

The first fanin is looked up with the second, and the result is looked up with each
remaining fanin, so gates with more than two inputs take more than one lookup. NAND, NOR
and XNOR use the AND, OR and XOR tables and invert the result at the end. NOT is done with
a small `invert` function (0 to 1, 1 to 0, X stays X), and BUF returns its input.

== Timing

`simulate` records `clock()` before the first vector and after the last one, so the CPU
time covers the simulation loop (including printing) but not reading the files.

== Building and running

```sh
make -C l6 C=S27 run M=table   # also runs lab5 to make l5/out/S27.lev
make -C l6 C=S27 run M=scan
make -C l6 C=S385 time         # times both methods
```

= Results

== S27

The output for S27 matches the example in the assignment, with both methods:

```text
INPUT  :0000 // G0, G1, G2, G3
STATE  :444 // G5, G6, G7
OUTPUT :4 // G17

INPUT  :0010
STATE  :044
OUTPUT :4

INPUT  :0100
STATE  :040
OUTPUT :4

INPUT  :1000
STATE  :041
OUTPUT :1

INPUT  :1111
STATE  :101
OUTPUT :1
```

== S359 and S385

S359 has 257 vectors and S385 has 7164. On S359 every state and output is known after the
first vector. On S385 most flip-flops are set within the first 100 vectors, but two of
them (`g25` and `g58`) are never set by the inputs, so they stay X for the whole run, and
so do two outputs. As noted in the Lab 5 report, `S359.v` drives each output twice, so
each S359 output line has 640 values instead of 320.

== CPU time

The times below are the average of 5 runs with output sent to `/dev/null`, built with
`-O2` and run in WSL (NixOS).

#table(
  columns: (auto, auto, auto, auto, auto),
  stroke: 0.5pt,
  [*Circuit*], [*Nodes*], [*Vectors*], [*Input scanning*], [*Table lookup*],
  [S27], [26], [5], [0.000007 s], [0.000007 s],
  [S359], [36220], [257], [0.053 s], [0.054 s],
  [S385], [38432], [7164], [0.670 s], [0.671 s],
)

The two methods take about the same time. The difference between them is smaller than
the difference between runs of the same method. There are a few reasons for this:

- Almost all gates have two inputs (all of them in S359, and 10075 of the 11448
  AND/OR/XOR type gates in S385), so input scanning can skip at most one input, and
  table lookup only needs one lookup.
- Most of the time is spent outside of `evaluate`. Profiling S385 with callgrind showed
  evaluate at about a fifth of the instructions for both methods. The rest is
  scheduling, the level loop and printing, which is the same code for both.
- Input scanning stops early on a controlling value but has more branches. Table lookup
  always reads every input but has no branches inside the loop. These roughly cancel
  out.

Input scanning should do better on circuits with many wide AND/OR gates, where it can
often stop after the first input. Table lookup handles XOR the same way as AND and OR,
and its cost does not depend on the input values.

== Verification

The S27 output was compared with the example in the assignment. For S359 and S385 we
checked that both methods print exactly the same output. `nix flake check` does this for
all three circuits: it runs lab5, then lab6 with both methods, and diffs the two outputs.

```text
circuit-tests> ==> simulating S27 with lab6 (scan)
circuit-tests> ==> simulating S27 with lab6 (table)
circuit-tests> ==> simulating S359 with lab6 (scan)
circuit-tests> ==> simulating S359 with lab6 (table)
circuit-tests> ==> simulating S385 with lab6 (scan)
circuit-tests> ==> simulating S385 with lab6 (table)
```
