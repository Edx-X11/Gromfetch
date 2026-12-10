cmake_minimum_required(VERSION 3.5...3.31)
project(gromfetch C)

set(CMAKE_C_STANDARD 11)

add_executable(gromfetch gromfetch.c)

# `ctest` (also run by the GitHub workflow) checks that gromfetch runs and prints its sections
enable_testing()
add_test(NAME runs COMMAND gromfetch)
set_tests_properties(runs PROPERTIES PASS_REGULAR_EXPRESSION "OS: .*CPU: .*Memory: [0-9]+ MB")
