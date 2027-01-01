{
  description = "C + CMake project template";

  inputs = {
    nixpkgs.url = "github:NixOS/nixpkgs/nixos-unstable";
  };

  outputs = {
    self,
    nixpkgs,
  }: let
    system = "x86_64-linux";
    pkgs = nixpkgs.legacyPackages.${system};
    clangFormatConfig = pkgs.writeText "clang-format" ''
      BasedOnStyle: LLVM
      AllowShortBlocksOnASingleLine: Never
      AllowShortFunctionsOnASingleLine: None
      AllowShortIfStatementsOnASingleLine: Never
      AllowShortLoopsOnASingleLine: false
    '';
  in {
    packages.${system}.default = pkgs.stdenv.mkDerivation {
      pname = "c";
      version = "0.1.0";
      src = ./.;

      cmakeBuildType = "Debug";
      dontStrip = true;
      hardeningDisable = ["fortify"];
      nativeBuildInputs = with pkgs; [
        cmake
        ninja
        pkg-config
      ];

      cmakeFlags = [
        "-DGIT_BIN=${pkgs.git}/bin/git"
        "-DDIRENV_BIN=${pkgs.direnv}/bin/direnv"
        # "-DENABLE_TESTS=ON"
      ];
    };

    devShells.${system}.default = pkgs.mkShell {
      inputsFrom = [self.packages.${system}.default];
      packages = with pkgs; [
        gdb
        clang-tools
      ];

      shellHook = ''
        ln -sf ${clangFormatConfig} .clang-format
        if [ ! -f build/compile_commands.json ]; then
          cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug -DGIT_BIN=${pkgs.git}/bin/git
        fi
      '';
    };
  };
}
