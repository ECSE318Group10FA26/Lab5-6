{
  lib,
  stdenv,
  typst,
}:
stdenv.mkDerivation {
  pname = "lab05-report";
  version = "0.1.0";

  src = lib.cleanSource ../.;

  nativeBuildInputs = [ typst ];

  dontConfigure = true;

  buildPhase = ''
    runHook preBuild
    for source in docs/*.typ; do
      output="$(basename "$source" .typ).pdf"
      typst compile --root . "$source" "$output"
    done
    runHook postBuild
  '';

  installPhase = ''
    mkdir -p $out
    for pdf in *.pdf; do
      install -m644 "$pdf" "$out/$pdf"
    done
  '';

  meta = with lib; {
    description = "ECSE 318 Lab 5 report";
    license = licenses.gpl3Plus;
    platforms = platforms.unix;
  };
}
