{
  lib,
  stdenv,
  l5,
  l6 ? null,
}:
stdenv.mkDerivation {
  pname = "circuit-tests";
  version = "0.1.0";

  src = lib.cleanSource ../.;

  nativeBuildInputs = [ l5 ] ++ lib.optional (l6 != null) l6;

  dontConfigure = true;

  buildPhase = ''
    runHook preBuild

    shopt -s nullglob
    circuits=(circuits/*.v)
    if [ ''${#circuits[@]} -eq 0 ]; then
      echo "no circuits found in circuits/" >&2
      exit 1
    fi

    for circuit in "''${circuits[@]}"; do
      name="$(basename "$circuit" .v)"
      vec="circuits/$name.vec"
      if [ ! -f "$vec" ]; then
        echo "missing test vector file: $vec" >&2
        exit 1
      fi

      ninputs="$(grep -c '^[[:space:]]*input[[:space:]]' "$circuit" || true)"
      if [ "$ninputs" -eq 0 ]; then
        echo "$circuit has no primary inputs" >&2
        exit 1
      fi

      # Every non-comment vector line is one primary-input pattern. Validate
      # the alphabet and width against the circuit's input declarations.
      lineno=0
      while IFS= read -r line || [ -n "$line" ]; do
        lineno=$((lineno + 1))
        case "$line" in
          "" | "#"* | "//"*) continue ;;
        esac
        if ! printf '%s' "$line" | grep -Eq '^[01xXzZ?]+$'; then
          echo "$vec:$lineno: invalid vector '$line'" >&2
          exit 1
        fi
        if [ "''${#line}" -ne "$ninputs" ]; then
          echo "$vec:$lineno: expected $ninputs bits, got ''${#line}" >&2
          exit 1
        fi
      done < "$vec"

      echo "==> levelizing $circuit with l5"
      parse_log="$(mktemp)"
      lab5 "$circuit" > "$parse_log"
      test -s "$parse_log"
      rm -f "$parse_log"

      # Once l6 exists, feed it the levelized netlist and exercise both
      # evaluators. They must agree on every vector.
      if command -v lab6 > /dev/null; then
        tmpdir="$(mktemp -d)"
        trap 'rm -rf "$tmpdir"' EXIT
        lab5 "$circuit" "$tmpdir/$name.lev"
        test -s "$tmpdir/$name.lev"
        for mode in scan table; do
          echo "==> simulating $name with lab6 ($mode)"
          lab6 "$tmpdir/$name.lev" "$vec" "$mode" > "$tmpdir/$name.$mode.out"
        done
        diff -u "$tmpdir/$name.scan.out" "$tmpdir/$name.table.out"
        rm -rf "$tmpdir"
        trap - EXIT
      fi
    done

    runHook postBuild
  '';

  installPhase = ''
    mkdir -p $out
    touch $out/passed
  '';

  meta = with lib; {
    description = "Circuit parser and test-vector checks for ECSE 318 Lab 5-6";
    license = licenses.gpl3Plus;
    platforms = platforms.unix;
  };
}
