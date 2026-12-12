{
  lib,
  writeShellApplication,
  coreutils,
  l5,
  l6,
}:
writeShellApplication {
  name = "lab56";
  runtimeInputs = [
    coreutils
    l5
    l6
  ];
  text = builtins.replaceStrings [ "#!/usr/bin/env bash\n" ] [ "" ] (builtins.readFile ./run-lab.sh);

  meta = with lib; {
    description = "Run Lab 5 levelization followed by Lab 6 simulation";
    license = licenses.gpl3Plus;
    platforms = platforms.unix;
    mainProgram = "lab56";
  };
}
