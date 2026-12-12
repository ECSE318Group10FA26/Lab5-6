# ECSE 318 — Lab 5 and Lab 6

Gate-level levelization (Lab 5) and event-driven, three-valued logic simulation (Lab 6)
for the ISCAS benchmark circuits in `circuits/`.

## Development environment

The repository is a Nix flake with a direnv integration.

```sh
direnv allow        # or: nix develop
```

The dev shell provides `gcc`, `make`, `bison`, `flex`, `gdb`, `valgrind`, `clang-tools`,
`typst`, `nil`, `nixd`, and the `treefmt` formatter wrapper.

## Building and running

```sh
# Lab 5 — insert fanout buffers, levelize, and print level counts
make -C l5 C=S27 run

# Lab 5 — write the levelized intermediate netlist to l5/out/S27.lev
make -C l5 C=S27 lev

# Lab 6 — simulate using table lookup or input scanning
make -C l6 C=S27 M=table
make -C l6 C=S27 M=scan

# Lab 6 — compare the runtime of both evaluators
make -C l6 C=S385 time
```

Available circuits are `S27`, `S359`, and `S385`.

To run Lab 5 and then Lab 6 in one step:

```sh
nix run .#lab56 -- S27
nix run .#lab56 -- S27 --mode scan
nix run .#lab56 -- S27 -m both
nix run .#lab56 -- circuits/S27.v circuits/S27.vec -m table
```

The script writes the intermediate netlist to a temporary directory and runs one Lab 6
evaluator, defaulting to `table`. In `both` mode it prints one simulation output, runs
both evaluators, and reports both CPU times at the end.

## Lab report

```sh
nix build .#report  # builds result/<report-name>.pdf for each docs/*.typ
```

The Typst source is `docs/lab_report_group_10_lab05.typ`.

## Formatting and checks

```sh
nix fmt             # treefmt: clang-format, nixfmt, mdformat, shellcheck, shfmt, typstyle
nix flake check     # builds the packages and runs all checks
```
