cmake_minimum_required(VERSION 3.20)
project(my-c-app VERSION 0.1.0 LANGUAGES C)

set(CMAKE_C_STANDARD 17)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

add_executable(${PROJECT_NAME} src/main.c)
target_compile_options(${PROJECT_NAME} PRIVATE -Wall -Wextra -Wpedantic)

# Required so `nix build` knows where to put the binary
install(TARGETS ${PROJECT_NAME} DESTINATION bin)
