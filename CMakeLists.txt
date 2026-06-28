cmake_minimum_required(VERSION 3.16)
project(gk_path VERSION 0.1.0 LANGUAGES CXX C)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)
FetchContent_Declare(
    spdlog
    GIT_REPOSITORY https://github.com/gabime/spdlog.git
    GIT_TAG        v1.15.3
)
FetchContent_MakeAvailable(spdlog)

configure_file(src/version.h.in src/version.h @ONLY)

# SQLite amalgamation — compiled as a plain C library
add_library(sqlite3 STATIC third_party/sqlite/sqlite3.c)
target_include_directories(sqlite3 PUBLIC third_party/sqlite)
set_target_properties(sqlite3 PROPERTIES C_STANDARD 99)
target_compile_definitions(sqlite3 PRIVATE
    SQLITE_THREADSAFE=1
    SQLITE_DEFAULT_WAL_SYNCHRONOUS=1
)

# Main executable
add_executable(gk_path_mgr
    src/cli/calculate.cpp
    src/cli/commands.cpp
    src/cli/lookups.cpp
    src/main_manager.cpp
    src/utils/database.cpp
    src/utils/expand.cpp
)
set_target_properties(gk_path_mgr PROPERTIES OUTPUT_NAME "gk-path-mgr")
target_include_directories(gk_path_mgr PRIVATE src third_party ${CMAKE_CURRENT_BINARY_DIR}/src)
target_link_libraries(gk_path_mgr PRIVATE sqlite3 spdlog::spdlog)

if(UNIX AND NOT APPLE)
    target_link_libraries(gk_path_mgr PRIVATE dl pthread)
endif()

# Minimal calc executable — no spdlog, no CLI11
add_executable(gk_path_calc
    src/main_calculate.cpp
    src/utils/database.cpp
    src/utils/expand.cpp
)
set_target_properties(gk_path_calc PROPERTIES OUTPUT_NAME "gk-path-calc")
target_include_directories(gk_path_calc PRIVATE src third_party)
target_link_libraries(gk_path_calc PRIVATE sqlite3)

if(UNIX AND NOT APPLE)
    target_link_libraries(gk_path_calc PRIVATE dl pthread)
endif()
