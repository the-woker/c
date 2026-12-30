#include <ctype.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

bool is_valid_project_name(const char *name) {
  if (name == NULL || name[0] == '\0' || name[0] == '-' || strlen(name) > 64) {
    return false;
  }
  for (size_t i = 0; name[i] != '\0'; i++) {
    unsigned char c = (unsigned char)name[i];
    if (!isalnum(c) && c != '-' && c != '_') {
      return false;
    }
  }
  return true;
}

int main(int argc, char **argv) {
  if (argc < 2) {
    fprintf(stderr, "Usage: %s <project_name>\n", *argv);
    return 1;
  }
  if (argc > 2) {
    printf("Using first argument provided as project name, will disregard any "
           "other arguments\n");
  };

  FILE *flake;
  const char *project_name = *(argv + 1);
  if (!is_valid_project_name(project_name)) {
    fprintf(stderr, "Error: Project name must only contain letters, numbers, "
                    "'-', or '_'\n");
    return 1;
  }
  flake = fopen("tmp/flake.nix", "w");
  if (flake == NULL) {
    printf("Failed to open flake.nix\n");
    return 1;
  }
  fprintf(flake,
          "{\n"
          "  description = \"C + CMake Project\";\n"
          "  inputs = {\n"
          "    nixpkgs.url = \"github:NixOS/nixpkgs/nixos-unstable\";\n"
          "  };\n\n"
          "  outputs = {\n"
          "    self,\n"
          "    nixpkgs,\n"
          "  }: let\n"
          "    system = \"x86_64-linux\";\n"
          "    pkgs = nixpkgs.legacyPackages.${system};\n"
          "    clangFormatConfig = pkgs.writeText \"clang-format\" \'\'\n"
          "      BasedOnStyle: LLVM\n"
          "      AllowShortBlocksOnASingleLine: Never\n"
          "      AllowShortFunctionsOnASingleLine: None\n"
          "      AllowShortIfStatementsOnASingleLine: Never\n"
          "      AllowShortLoopsOnASingleLine: false\n"
          "    '\';\n"
          "  in {\n"
          "    packages.${system}.default = pkgs.stdenv.mkDerivation {\n"
          "      pname = \"%s\";\n"
          "      version = \"0.1.0\";\n"
          "      src = ./.;\n\n"
          "      nativeBuildInputs = with pkgs; [\n"
          "        cmake\n"
          "        ninja\n"
          "        pkg-config\n"
          "      ];\n\n"
          "      cmakeFlags = [];\n"
          "    };\n\n"
          "    devShells.${system}.default = pkgs.mkShell {\n"
          "      inputsFrom = [self.packages.${system}.default];\n"
          "      packages = with pkgs; [\n"
          "        gdb\n"
          "        clang-tools\n"
          "      ];\n\n"
          "      shellHook = \'\'\n"
          "        ln -sf ${clangFormatConfig} .clang-format\n"
          "        if [ ! -f build/compile_commands.json ]; then\n"
          "          cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug\n"
          "        fi\n"
          "      \'\';\n"
          "    };\n"
          "  };\n"
          "}",
          project_name);
  fclose(flake);

  FILE *clangd;
  clangd = fopen("tmp/.clangd", "w");
  if (clangd == NULL) {
    printf("Failed to open .clangd\n");
    return 1;
  }
  fprintf(clangd, "CompileFlags:\n  CompilationDatabase: build");
  fclose(clangd);

  FILE *cmakelists;
  cmakelists = fopen("tmp/CMakeLists.txt", "w");
  if (cmakelists == NULL) {
    printf("Failed to open CMakeLists.txt\n");
    return 1;
  }
  fprintf(cmakelists,
          "cmake_minimum_required(VERSION 3.20)\n"
          "project(%s VERSION 0.1.0 LANGUAGES C)\n\n"
          "set(CMAKE_C_STANDARD 17)\n"
          "set(CMAKE_C_STANDARD_REQUIRED ON)\n"
          "set(CMAKE_EXPORT_COMPILE_COMMANDS ON)\n\n"
          "file(GLOB_RECURSE SOURCES CONFIGURE_DEPENDS \"src/*.c\")"
          "add_executable(${PROJECT_NAME} ${SOURCES})\n\n"
          "target_include_directories(${PROJECT_NAME} PRIVATE include)\n"
          "target_compile_options(${PROJECT_NAME} PRIVATE -Wall -Wextra "
          "-Wpedantic)\n\n"
          "install(TARGETS ${PROJECT_NAME} DESTINATION bin)",
          project_name);
  fclose(cmakelists);

  FILE *gitignore;
  gitignore = fopen("tmp/.gitignore", "w");
  if (gitignore == NULL) {
    printf("Failed to open .gitignore\n");
    return 1;
  }
  fprintf(gitignore, "/build/\n"
                     "/result/\n"
                     "/.direnv/");
  fclose(gitignore);
  return 0;
}
