{
  description = "ECSE 318 Group 10 Lab 5-6";

  inputs = {
    nixpkgs.url = "github:NixOS/nixpkgs/nixos-unstable";
    flake-utils.url = "github:numtide/flake-utils";
    treefmt-nix = {
      url = "github:numtide/treefmt-nix";
      inputs.nixpkgs.follows = "nixpkgs";
    };
  };

  outputs =
    {
      self,
      nixpkgs,
      flake-utils,
      treefmt-nix,
      ...
    }:
    flake-utils.lib.eachDefaultSystem (
      system:
      let
        pkgs = import nixpkgs { inherit system; };

        l5 = pkgs.callPackage ./nix/l5.nix { };
        l6 = pkgs.callPackage ./nix/l6.nix { };
        lab56 = pkgs.callPackage ./nix/run-lab.nix {
          inherit l5 l6;
        };
        report = pkgs.callPackage ./nix/report.nix { };

        circuits = pkgs.callPackage ./nix/circuit-tests.nix {
          inherit l5 l6;
        };

        valgrind = pkgs.callPackage ./nix/l5-valgrind.nix {
          inherit l5;
        };

        treefmtconfig = treefmt-nix.lib.evalModule pkgs {
          projectRootFile = "flake.nix";
          programs = {
            clang-format.enable = true;
            mdformat = {
              enable = true;
              plugins = ps: [
                ps.mdformat-gfm
                ps.mdformat-frontmatter
              ];
              settings = {
                wrap = 88;
                end-of-line = "lf";
              };
            };
            nixfmt.enable = true;
            shellcheck.enable = true;
            shfmt.enable = true;
            typstyle.enable = true;
          };
          settings = {
            formatter.shellcheck.excludes = [ ".envrc" ];
          };
        };
      in
      {
        packages = {
          default = l5;
          inherit
            l5
            l6
            lab56
            report
            ;
        };

        apps =
          let
            lab56App = {
              type = "app";
              program = "${lab56}/bin/lab56";
            };
          in
          {
            lab56 = lab56App;
            default = lab56App;
          };

        checks = {
          formatting = treefmtconfig.config.build.check self;
          inherit
            l5
            l6
            circuits
            valgrind
            report
            ;
        };

        formatter = treefmtconfig.config.build.wrapper;

        devShells.default = pkgs.mkShell {
          name = "ecse318-group10-lab5-6";

          packages = with pkgs; [
            bison
            flex
            gcc
            gdb
            gnumake
            valgrind
            clang-tools
            nil
            nixd
            typst
            treefmtconfig.config.build.wrapper
          ];

          shellHook = ''
            echo "ECSE 318 Lab 5-6 dev shell"
            echo "  make -C l5 C=S27 run       # levelize and inspect the S27 circuit"
            echo "  make -C l5 C=S27 lev       # write the intermediate netlist"
            echo "  make -C l6 C=S27 M=table   # simulate with table lookup"
            echo "  make -C l6 C=S27 M=scan    # simulate with input scanning"
            echo "  nix fmt                    # format the tree"
            echo "  nix flake check            # build packages and run checks"
          '';
        };
      }
    );
}
