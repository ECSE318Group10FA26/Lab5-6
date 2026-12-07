{
  lib,
  stdenv,
  l5,
  valgrind,
}:
stdenv.mkDerivation {
  pname = "lab5-valgrind";
  version = "0.1.0";

  src = lib.cleanSource ../.;

  nativeBuildInputs = [
    l5
    valgrind
  ];

  dontConfigure = true;

  buildPhase = ''
    runHook preBuild

    tmpdir="$(mktemp -d)"
    trap 'rm -rf "$tmpdir"' EXIT

    shopt -s nullglob
    circuits=(circuits/*.v)
    if [ ''${#circuits[@]} -eq 0 ]; then
      echo "no circuits found in circuits/" >&2
      exit 1
    fi

    for circuit in "''${circuits[@]}"; do
      name="$(basename "$circuit" .v)"
      outfile="$tmpdir/$name.lev"

      echo "==> valgrind: $circuit"
      valgrind \
        --quiet \
        --error-exitcode=99 \
        --leak-check=full \
        --show-leak-kinds=definite,possible \
        --errors-for-leak-kinds=definite,possible \
        lab5 "$circuit" "$outfile" > /dev/null

      test -s "$outfile"
    done

    runHook postBuild
  '';

  installPhase = ''
    mkdir -p $out
    touch $out/passed
  '';

  meta = with lib; {
    description = "Valgrind checks for the ECSE 318 Lab 5 parser";
    license = licenses.gpl3Plus;
    platforms = platforms.unix;
  };
}
