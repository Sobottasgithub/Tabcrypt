{
  description = "Tabcrypt";

  inputs = {
    nixpkgs.url = "github:nixos/nixpkgs?ref=nixos-unstable";

    tablog = {
      url = "github:Sobottasgithub/tablog";
    };
  };

  outputs =
    {
      self,
      nixpkgs,
      tablog,
    }:
    let
      system = "x86_64-linux";
      pkgs = import nixpkgs { inherit system; };

      version = "0.0.3";

      libtablog = tablog.packages.${system}.lib;

      commonDeps = with pkgs; [
        cmake
        gcc
        gnumake
        libtablog
        libsodium
      ];

      testDeps = with pkgs; [
        catch2_3
      ];

      mkTabcryptPackage =
        {
          pname,
          buildTarget,
          enableLib ? false,
          enableTest ? false,
          verbose ? false,
          extraInputs ? [ ],
        }:
        pkgs.stdenv.mkDerivation {
          inherit pname version;
          src = ./.;

          buildInputs = commonDeps ++ extraInputs;

          configurePhase = ''
            cmake -B build -S $src \
              -DCMAKE_BUILD_TYPE=Release \
              -DDEF_TABCRYPT=${if enableLib then "ON" else "OFF"} \
              -DDEF_TEST=${if enableTest then "ON" else "OFF"}
              -DTABCRYPT_VERBOSE=${if verbose then "ON" else "OFF"}
          '';

          buildPhase = ''
            cmake --build build \
              --target ${buildTarget} \
              -j$NIX_BUILD_CORES
          '';

          doCheck = enableTest;
          checkPhase = ''
            ctest --test-dir build --output-on-failure
          '';

          installPhase = ''
            cmake --install build --prefix=$out
            cp LICENSE $out/
          '';
        };

    in
    {
      packages.${system} =
        let
          lib = mkTabcryptPackage {
            pname = "libtabcrypt";
            buildTarget = "tabcrypt";
            enableLib = true;
          };
        in
        {
          inherit lib libtablog;

          test = mkTabcryptPackage {
            pname = "tabcrypt-test";
            buildTarget = "tabcrypt-test";
            enableTest = true;
            extraInputs = [ lib ] ++ testDeps;
          };

          verbose = mkTabcryptPackage {
            pname = "tabcrypt-verbose";
            buildTarget = "libtabcrypt-full";
            enableLib = true;
            enableTest = true;
            verbose = true;
            extraInputs = testDeps;
          };

          full = mkTabcryptPackage {
            pname = "libtabcrypt-full";
            buildTarget = "all";
            enableLib = true;
            enableTest = true;
            extraInputs = testDeps;
          };

          default = self.packages.${system}.lib;
        };

      checks.${system}.test = self.packages.${system}.test;

      # Convienience alias for test "[benchmark]"
      apps.${system}.benchmark = {
        type = "app";
        program = "${pkgs.writeShellScript "tabcrypt-benchmark" ''
          exec ${self.packages.${system}.test}/bin/tabcrypt-test "[benchmark]" "$@"
        ''}";
      };

      devShells.${system}.default = pkgs.mkShell {
        packages =
          commonDeps
          ++ testDeps
          ++ [
            pkgs.bridge-utils
            pkgs.clang-tools

            pkgs.man-db
            pkgs.man-pages
            pkgs.man-pages-posix
            pkgs.stdman
          ];

        extraOutputsToInstall = [
          "man"
          "doc"
        ];

        shellHook = ''
          export MANPATH="${pkgs.man-pages}/share/man:${pkgs.man-pages-posix}/share/man:$MANPATH"
          cmake -B build -DCMAKE_EXPORT_COMPILE_COMMANDS=ON
          git status
        '';
      };
    };
}
