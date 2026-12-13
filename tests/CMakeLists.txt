find_package(Python3 3.10 REQUIRED COMPONENTS Interpreter)
add_executable(pentazen_tests
    test_main.cpp
    game/board_test.cpp
    search/search_test.cpp
    search/time_control_test.cpp
    search/transposition_table_test.cpp
)
target_include_directories(pentazen_tests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(pentazen_tests PRIVATE pentazen_core)

set(cases
    coordinates undo openings freestyle
    move_order forced_moves fixed_depth vcf cache cache_distance clock workers
)
if(PENTAZEN_BOARD_SIZE EQUAL 15)
    list(APPEND cases standard renju gomocup)
endif()
foreach(case IN LISTS cases)
    add_test(NAME pentazen.${case} COMMAND pentazen_tests ${case})
    set_tests_properties(pentazen.${case} PROPERTIES
        WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/fixtures" TIMEOUT 30)
endforeach()

add_test(NAME pentazen.protocol
    COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/protocol/interactive.py"
            $<TARGET_FILE:pbrain-PentaZen> ${PENTAZEN_BOARD_SIZE})
set_tests_properties(pentazen.protocol PROPERTIES TIMEOUT 30)
add_test(NAME pentazen.patterns
    COMMAND "${CMAKE_COMMAND}" "-DFILE=${patterns}" "-DSIZE=${PENTAZEN_BOARD_SIZE}"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/check_patterns.cmake")
