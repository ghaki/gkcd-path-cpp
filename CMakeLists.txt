cmake_minimum_required(VERSION 3.16)
project(gkcd_path VERSION 0.1.0 LANGUAGES CXX C)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

option(COVERAGE "Enable gcov code coverage instrumentation" OFF)
if(COVERAGE)
    if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
        add_compile_options(--coverage -O0 -g)
        add_link_options(--coverage)
    else()
        message(WARNING "COVERAGE=ON is only supported with GCC or Clang")
    endif()
endif()

set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)

include(FetchContent)
FetchContent_Declare(
    spdlog
    GIT_REPOSITORY https://github.com/gabime/spdlog.git
    GIT_TAG        v1.15.3
)
FetchContent_MakeAvailable(spdlog)

configure_file(src/version.h.in src/version.h @ONLY)

# release.cpp is regenerated on every build with the current timestamp.
# Only that file recompiles; only its dependents relink.
set(RELEASE_CPP ${CMAKE_CURRENT_BINARY_DIR}/src/release.cpp)
add_custom_target(release_stamp ALL
    COMMAND ${CMAKE_COMMAND}
        -DSRC=${CMAKE_CURRENT_SOURCE_DIR}/src/release.cpp.in
        -DDST=${RELEASE_CPP}
        -P ${CMAKE_CURRENT_SOURCE_DIR}/cmake/release_timestamp.cmake
    BYPRODUCTS ${RELEASE_CPP}
    COMMENT "Stamping release timestamp"
)

# SQLite amalgamation — compiled as a plain C library
add_library(sqlite3 STATIC third_party/sqlite/sqlite3.c)
target_include_directories(sqlite3 PUBLIC third_party/sqlite)
set_target_properties(sqlite3 PROPERTIES C_STANDARD 99)
target_compile_definitions(sqlite3 PRIVATE
    SQLITE_THREADSAFE=1
    SQLITE_DEFAULT_WAL_SYNCHRONOUS=1
)

# Main executable
add_executable(gkcd_path_manage
    src/cli/commands.cpp
    src/cli/expand.cpp
    src/cli/pathways.cpp
    src/main_manage.cpp
    src/utils/database.cpp
    src/utils/dumps.cpp
    src/utils/expand.cpp
    src/utils/helpers.cpp
    ${RELEASE_CPP}
)
set_target_properties(gkcd_path_manage PROPERTIES OUTPUT_NAME "gkcd-path-manage")
target_include_directories(gkcd_path_manage PRIVATE src third_party ${CMAKE_CURRENT_BINARY_DIR}/src)
target_link_libraries(gkcd_path_manage PRIVATE sqlite3 spdlog::spdlog)
add_dependencies(gkcd_path_manage release_stamp)

if(UNIX AND NOT APPLE)
    target_link_libraries(gkcd_path_manage PRIVATE dl pthread)
endif()

# Minimal expand executable — no spdlog, no CLI11
add_executable(gkcd_path_expand
    src/main_expand.cpp
    src/utils/database.cpp
    src/utils/expand.cpp
    src/utils/helpers.cpp
    ${RELEASE_CPP}
)
set_target_properties(gkcd_path_expand PROPERTIES OUTPUT_NAME "gkcd-path-expand")
target_include_directories(gkcd_path_expand PRIVATE src third_party ${CMAKE_CURRENT_BINARY_DIR}/src)
target_link_libraries(gkcd_path_expand PRIVATE sqlite3)
add_dependencies(gkcd_path_expand release_stamp)

if(UNIX AND NOT APPLE)
    target_link_libraries(gkcd_path_expand PRIVATE dl pthread)
endif()

# ── Tests ────────────────────────────────────────────────────────────────────
FetchContent_Declare(
    googletest
    GIT_REPOSITORY https://github.com/google/googletest.git
    GIT_TAG        v1.14.0
)
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

enable_testing()

add_executable(gkcd_path_tests
    tests/test_cli.cpp
    tests/test_database.cpp
    tests/test_dumps.cpp
    tests/test_expand_dots.cpp
    tests/test_expand.cpp
    tests/test_format.cpp
    tests/test_helpers.cpp
    tests/test_resolve.cpp
    src/cli/commands.cpp
    src/cli/expand.cpp
    src/cli/pathways.cpp
    src/utils/database.cpp
    src/utils/dumps.cpp
    src/utils/expand.cpp
    src/utils/helpers.cpp
)
set_target_properties(gkcd_path_tests PROPERTIES OUTPUT_NAME "gkcd-path-tests")
target_include_directories(gkcd_path_tests PRIVATE src third_party ${CMAKE_CURRENT_BINARY_DIR}/src)
target_link_libraries(gkcd_path_tests PRIVATE sqlite3 spdlog::spdlog GTest::gtest_main)
if(UNIX AND NOT APPLE)
    target_link_libraries(gkcd_path_tests PRIVATE dl pthread)
endif()

include(GoogleTest)
gtest_discover_tests(gkcd_path_tests)
