# The generator and the engine share the row layout and material codes.
# Keep generated data out of the source tree, including for parallel builds.
add_executable(pattern-generator tools/patterns/main.cpp tools/patterns/line.cpp)
target_link_libraries(pattern-generator PRIVATE engine_options)
if(MSVC)
    target_compile_options(pattern-generator PRIVATE /bigobj)
else()
    target_compile_options(pattern-generator PRIVATE -O3)
endif()

set(patterns "${CMAKE_CURRENT_BINARY_DIR}/patterns-${PENTAZEN_BOARD_SIZE}.bin")
add_custom_command(
    OUTPUT "${patterns}"
    COMMAND pattern-generator "${patterns}.tmp"
    COMMAND "${CMAKE_COMMAND}" -E rename "${patterns}.tmp" "${patterns}"
    DEPENDS pattern-generator
    COMMENT "Generating ${PENTAZEN_BOARD_SIZE}x${PENTAZEN_BOARD_SIZE} line patterns"
    VERBATIM
)
add_custom_target(generate-patterns DEPENDS "${patterns}")

# Both the engine and the tests link the same immutable data.
if(WIN32)
    enable_language(RC)
    set(source "${CMAKE_CURRENT_BINARY_DIR}/patterns.rc")
    configure_file(cmake/patterns.rc.in "${source}" @ONLY)
elseif(CMAKE_SYSTEM_NAME STREQUAL "Linux")
    enable_language(ASM)
    set(source "${CMAKE_CURRENT_BINARY_DIR}/patterns.S")
    configure_file(cmake/patterns.S.in "${source}" @ONLY)
else()
    message(FATAL_ERROR "Embedded patterns require Windows or Linux")
endif()
set_property(SOURCE "${source}" PROPERTY OBJECT_DEPENDS "${patterns}")
add_library(pattern_data OBJECT "${source}")
add_dependencies(pattern_data generate-patterns)
