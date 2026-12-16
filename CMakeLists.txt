cmake_minimum_required(VERSION 3.16)

project(kiroku
    VERSION 2.1.0
    DESCRIPTION "YouTube links in, transcripts and videos out"
    LANGUAGES CXX)

# ─── Global options ───────────────────────────────────────────────────────────

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "" FORCE)
endif()

option(KIROKU_BUILD_APP   "Build the kiroku CLI (requires libcurl)" ON)
option(KIROKU_BUILD_TESTS "Build the unit tests"                     ON)

# Warnings, kept consistent with the Makefile.
if(MSVC)
    add_compile_options(/W4 /permissive-)
else()
    add_compile_options(-Wall -Wextra -Wpedantic)
endif()

# ─── Vendored nlohmann/json ────────────────────────────────────────────────────
#
# A single-header copy lives in third_party/nlohmann/json.hpp so a fresh clone
# builds (and tests run) without any system json package. If the platform ships
# its own nlohmann-json the vendored copy is harmless — both expose the same
# <nlohmann/json.hpp> include and identical API.

add_library(nlohmann_json_vendored INTERFACE)
target_include_directories(nlohmann_json_vendored
    SYSTEM INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/third_party)

# ─── App target ────────────────────────────────────────────────────────────────

if(KIROKU_BUILD_APP)
    find_package(CURL REQUIRED)

    add_executable(kiroku src/kiroku.cpp)
    target_link_libraries(kiroku PRIVATE CURL::libcurl nlohmann_json_vendored)

    find_package(Threads REQUIRED)
    target_link_libraries(kiroku PRIVATE Threads::Threads)

    # Windows clipboard uses the Win32 user32 API directly.
    if(WIN32)
        target_link_libraries(kiroku PRIVATE user32)
    endif()

    include(GNUInstallDirs)
    install(TARGETS kiroku RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
endif()

# ─── Tests target ──────────────────────────────────────────────────────────────
#
# The tests cover only the pure logic in the src/ headers, so they need neither
# libcurl nor threads — they build and run on any toolchain with the vendored
# headers. doctest is vendored at tests/doctest.h. Same sources as the Makefile.

if(KIROKU_BUILD_TESTS)
    enable_testing()

    add_executable(kiroku_tests tests/test_core.cpp tests/test_v2.cpp tests/test_json.cpp)
    target_link_libraries(kiroku_tests PRIVATE nlohmann_json_vendored)
    # Absolute fixture path, so ctest and a bare run both find tests/fixtures.
    target_compile_definitions(kiroku_tests PRIVATE
        KIROKU_FIXTURE_DIR="${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures")
    # Vendored doctest lives in tests/; mark it SYSTEM so its macro-heavy header
    # doesn't drown the build log in warnings under -Wall/-Wextra or /W4.
    target_include_directories(kiroku_tests SYSTEM PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/tests)

    add_test(NAME core_unit_tests COMMAND kiroku_tests)
endif()
