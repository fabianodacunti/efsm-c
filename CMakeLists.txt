cmake_minimum_required(VERSION 3.20)

# The library version is defined only by the EFSM_VERSION_* macros in
# include/efsm.h, so it is not repeated here.
project(efsm LANGUAGES C)

set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

option(EFSM_WARNINGS_AS_ERRORS "Treat compiler warnings as errors" OFF)

# Strict warnings for the library, the tests and the examples.
add_library(efsm_warnings INTERFACE)
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(efsm_warnings INTERFACE -Wall -Wextra -Wpedantic)
    if(EFSM_WARNINGS_AS_ERRORS)
        target_compile_options(efsm_warnings INTERFACE -Werror)
    endif()
endif()

# The library. Projects that use it see only the include directory, not the
# strict warnings.
add_library(efsm STATIC src/efsm.c)
add_library(efsm::efsm ALIAS efsm)
target_include_directories(efsm PUBLIC ${PROJECT_SOURCE_DIR}/include)
target_link_libraries(efsm PRIVATE efsm_warnings)

option(EFSM_BUILD_TESTS "Build the efsm tests" ON)

if(EFSM_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()

option(EFSM_BUILD_EXAMPLES "Build the efsm examples" ON)

if(EFSM_BUILD_EXAMPLES)
    add_subdirectory(examples)
endif()
