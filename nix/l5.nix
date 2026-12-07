{
  lib,
  stdenv,
  bison,
  flex,
}:
stdenv.mkDerivation {
  pname = "lab5";
  version = "0.1.0";

  src = lib.cleanSource ../.;

  nativeBuildInputs = [
    bison
    flex
  ];

  dontConfigure = true;

  buildPhase = ''
    runHook preBuild
    make -C l5
    runHook postBuild
  '';

  installPhase = ''
    runHook preInstall
    install -Dm755 l5/build/lab5 $out/bin/lab5
    runHook postInstall
  '';

  meta = with lib; {
    description = "ECSE 318 Lab 5 gate levelization tool";
    license = licenses.gpl3Plus;
    platforms = platforms.unix;
    mainProgram = "lab5";
  };
}
