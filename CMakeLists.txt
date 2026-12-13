cmake_minimum_required(VERSION 3.25)
project(PentaZen VERSION 0.4.18 LANGUAGES CXX)

include(CTest)
find_package(Threads REQUIRED)
set(PENTAZEN_BOARD_SIZE "15" CACHE STRING "Board side length (15 or 20)")
set_property(CACHE PENTAZEN_BOARD_SIZE PROPERTY STRINGS 15 20)
if(NOT PENTAZEN_BOARD_SIZE MATCHES "^(15|20)$")
    message(FATAL_ERROR "PENTAZEN_BOARD_SIZE must be 15 or 20")
endif()
if(CMAKE_CROSSCOMPILING)
    message(FATAL_ERROR "Use a native build to run the pattern generator")
endif()

set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
add_library(engine_options INTERFACE)
target_compile_features(engine_options INTERFACE cxx_std_20)
target_compile_definitions(engine_options INTERFACE
    PENTAZEN_BOARD_SIZE=${PENTAZEN_BOARD_SIZE}
    PENTAZEN_VERSION="${PROJECT_VERSION}"
)
target_include_directories(engine_options INTERFACE "${PROJECT_SOURCE_DIR}/src")
if(MSVC)
    target_compile_options(engine_options INTERFACE $<$<COMPILE_LANGUAGE:CXX>:/W4;/permissive-;/utf-8;/EHsc>)
    target_link_options(engine_options INTERFACE /STACK:8388608)
else()
    target_compile_options(engine_options INTERFACE $<$<COMPILE_LANGUAGE:CXX>:-Wall;-Wextra;-Wpedantic>)
    if(MINGW)
        target_link_options(engine_options INTERFACE -static -Wl,--stack,8388608)
    endif()
endif()

include(cmake/Patterns.cmake)
add_library(pentazen_core STATIC
    src/game/board.cpp
    src/game/rules.cpp
    src/eval/patterns.cpp
    src/eval/incremental.cpp
    src/search/move_picker.cpp
    src/search/search.cpp
    src/search/vcf.cpp
    src/search/transposition_table.cpp
    src/search/worker_pool.cpp
)
target_link_libraries(pentazen_core PUBLIC engine_options Threads::Threads)
target_sources(pentazen_core INTERFACE $<TARGET_OBJECTS:pattern_data>)

add_executable(pbrain-PentaZen
    src/main.cpp
    src/protocol/gomocup.cpp
    src/protocol/input.cpp
    src/protocol/search_output.cpp
)
target_link_libraries(pbrain-PentaZen PRIVATE pentazen_core)
install(TARGETS pbrain-PentaZen RUNTIME DESTINATION bin)

if(BUILD_TESTING)
    add_subdirectory(tests)
endif()

find_program(CLANG_FORMAT NAMES clang-format-22 clang-format)
if(CLANG_FORMAT)
    file(GLOB_RECURSE format_files CONFIGURE_DEPENDS
        src/*.cpp src/*.h tools/*.cpp tools/*.h tests/*.cpp tests/*.h)
    add_custom_target(format-check COMMAND "${CLANG_FORMAT}" --dry-run --Werror ${format_files} VERBATIM)
    add_custom_target(format COMMAND "${CLANG_FORMAT}" -i ${format_files} VERBATIM)
endif()
