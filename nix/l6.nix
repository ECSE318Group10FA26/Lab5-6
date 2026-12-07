{
  lib,
  stdenv,
}:
stdenv.mkDerivation {
  pname = "lab6";
  version = "0.1.0";

  src = lib.cleanSource ../.;

  dontConfigure = true;

  buildPhase = ''
    runHook preBuild
    make -C l6
    runHook postBuild
  '';

  installPhase = ''
    runHook preInstall
    install -Dm755 l6/build/lab6 $out/bin/lab6
    runHook postInstall
  '';

  meta = with lib; {
    description = "ECSE 318 Lab 6 event-driven logic simulator";
    license = licenses.gpl3Plus;
    platforms = platforms.unix;
    mainProgram = "lab6";
  };
}
