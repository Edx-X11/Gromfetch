cmake_minimum_required(VERSION 3.5...3.31)
project(gromfetch C)

set(CMAKE_C_STANDARD 11)

# Windows: bundle the C runtime into the .exe so it runs without the VC++ redistributable
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

add_executable(gromfetch gromfetch.c)

if(WIN32)
  target_link_libraries(gromfetch PRIVATE dxgi dxguid advapi32)
  if(MSVC)
    target_compile_definitions(gromfetch PRIVATE _CRT_SECURE_NO_WARNINGS)
  endif()
endif()

# macOS: Apple's own frameworks, for the GPU's name
if(APPLE)
  target_link_libraries(gromfetch PRIVATE "-framework IOKit" "-framework CoreFoundation")
endif()

# `ctest` (also run by the GitHub workflows) checks that gromfetch runs and prints its sections
enable_testing()
add_test(NAME runs COMMAND gromfetch)
set_tests_properties(runs PROPERTIES PASS_REGULAR_EXPRESSION "OS: .*CPU: .*Memory: [0-9]+ MB")
