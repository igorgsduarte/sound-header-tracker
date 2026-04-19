# ─────────────────────────────────────────────────────────────────────────────
# Tests
# ─────────────────────────────────────────────────────────────────────────────
enable_testing()

add_executable(orientation_tests test/orientation_tests.cpp)
target_link_libraries(orientation_tests
    PRIVATE
        sht_lib
)
add_test(NAME orientation_tests COMMAND orientation_tests)

add_executable(startup_tests test/startup_tests.cpp)
target_link_libraries(startup_tests
    PRIVATE
        sht_lib
)
add_test(NAME startup_tests COMMAND startup_tests)

add_executable(pipeline_tests test/pipeline_tests.cpp)
target_link_libraries(pipeline_tests
    PRIVATE
        sht_lib
)
add_test(NAME pipeline_tests COMMAND pipeline_tests)

add_executable(hotkey_tests test/hotkey_tests.cpp)
target_link_libraries(hotkey_tests
    PRIVATE
        sht_lib
)
add_test(NAME hotkey_tests COMMAND hotkey_tests)

add_executable(brt_tests test/brt_tests.cpp)
target_link_libraries(brt_tests
    PRIVATE
        sht_lib
)
add_test(NAME brt_tests COMMAND brt_tests)
