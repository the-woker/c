#include <ctype.h>
#include <errno.h>
#include <spawn.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

#ifndef GIT_BIN
#define GIT_BIN                                                                \
  "/run/current-system/sw/bin/git" // Fallback if compiled outside Nix
#endif

#ifndef DIRENV_BIN
#define DIRENV_BIN                                                             \
  "/run/current-system/sw/bin/direnv" // Fallback if compiled outside Nix
#endif

extern char **environ;

FILE *openFile(const char *filename) {

  FILE *file = fopen(filename, "w");
  if (file == NULL) {
    printf("Failed to open %s\n", filename);
    exit(1);
  }
  return file;
}

int run_git(char *const git_argv[]) {
  pid_t pid;
  int status = posix_spawn(&pid, GIT_BIN, NULL, NULL, git_argv, environ);
  if (status != 0) {
    perror("posix_spawn failed");
    return -1;
  }

  waitpid(pid, &status, 0);
  return WIFEXITED(status) ? WEXITSTATUS(status) : -1;
}

int run_direnv(char *const direnv_argv[]) {
  pid_t pid;
  int status = posix_spawn(&pid, DIRENV_BIN, NULL, NULL, direnv_argv, environ);
  if (status != 0) {
    perror("posix_spawn failed");
    return -1;
  }

  waitpid(pid, &status, 0);
  return WIFEXITED(status) ? WEXITSTATUS(status) : -1;
}

int init_and_track_repo(void) {
  char *init_argv[] = {"git", "init", NULL};
  if (run_git(init_argv) != 0) {
    return -1;
  }

  char *add_argv[] = {"git", "add", ".", NULL};
  if (run_git(add_argv) != 0) {
    return -1;
  }

  return 0;
}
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
  if (mkdir(project_name, 0755) != 0) {
    perror("Failed to create project directory");
    return 1;
  }

  if (chdir(project_name) != 0) {
    perror("Failed to enter project directory");
    return 1;
  }
  flake = openFile("flake.nix");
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
          "      IndentWidth: 4\n"
          "      TabWidth: 4\n"
          "      UseTab: Never\n"
          "      BreakBeforeBraces: Attach\n"
          "      PointerAlignment: Right\n"
          "      AllowShortIfStatementsOnASingleLine: AllIfsAndElse\n"
          "      AlignConsecutiveAssignments: Consecutive\n"
          "      SortIncludes: Never\n"
          "      ColumnLimit: 100\n"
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

  FILE *clangd = openFile(".clangd");
  fprintf(clangd, "CompileFlags:\n  CompilationDatabase: build");
  fclose(clangd);

  FILE *cmakelists = openFile("CMakeLists.txt");
  fprintf(cmakelists,
          "cmake_minimum_required(VERSION 3.20)\n"
          "project(%s VERSION 0.1.0 LANGUAGES C)\n\n"
          "set(CMAKE_C_STANDARD 17)\n"
          "set(CMAKE_C_STANDARD_REQUIRED ON)\n"
          "set(CMAKE_EXPORT_COMPILE_COMMANDS ON)\n\n"
          "file(GLOB_RECURSE SOURCES CONFIGURE_DEPENDS \"src/*.c\")\n"
          "add_executable(${PROJECT_NAME} ${SOURCES})\n\n"
          "target_include_directories(${PROJECT_NAME} PRIVATE include)\n"
          "target_compile_options(${PROJECT_NAME} PRIVATE -Wall -Wextra "
          "-Wpedantic)\n\n"
          "install(TARGETS ${PROJECT_NAME} DESTINATION bin)",
          project_name);
  fclose(cmakelists);

  FILE *gitignore = openFile(".gitignore");
  fprintf(gitignore, "/build/\n"
                     "/result/\n"
                     "/.direnv/");
  fclose(gitignore);

  FILE *envrc = openFile(".envrc");
  fprintf(envrc, "use flake");
  fclose(envrc);

  if (mkdir("src", 0755) != 0 && errno != EEXIST) {
    perror("mkdir failed");
    return 1;
  }
  FILE *mainc = openFile("src/main.c");
  fprintf(mainc, "#include <stdio.h>\n\n"
                 "int main(void){\n"
                 "  printf(\"Hello World!\");\n"
                 "  return 0;\n"
                 "}");
  fclose(mainc);
  if (init_and_track_repo() != 0) {
    perror("Failed to run git init and/or git add .");
    return 1;
  }

  char *direnv_argv[] = {"direnv", "allow", NULL};
  if (run_direnv(direnv_argv) != 0) {
    return -1;
  }

  return 0;
}
