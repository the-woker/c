{
  description = "C + CMake project";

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
      pname = "my-c-app";
      version = "0.1.0";
      src = ./.;

      nativeBuildInputs = with pkgs; [
        cmake
        ninja
        pkg-config
      ];

      buildInputs = with pkgs; [];

      postInstall = ''
        cp compile_commands.json $out/
      '';
    };

    devShells.${system}.default = pkgs.mkShell {
      inputsFrom = [self.packages.${system}.default];
      packages = with pkgs; [
        gdb
        clang-tools
      ];

      shellHook = ''
        ln -sf ${clangFormatConfig} .clang-format
      '';
    };
  };
}
