add_library(streamwcLib STATIC src/counter.cpp src/reader.cpp)
target_include_directories(streamwcLib PUBLIC include)

add_executable(demo_streamwc src/main.cpp)
target_link_libraries(demo_streamwc PRIVATE streamwcLib)

find_package(GTest REQUIRED)

add_executable(streamwc_tests tests/counter_test.cpp)
target_link_libraries(streamwc_tests PRIVATE streamwcLib GTest::gtest_main)
find_package(Python3 REQUIRED COMPONENTS Interpreter)

add_test(
        NAME streamwc_cli_tests
        COMMAND
        ${Python3_EXECUTABLE}
        ${CMAKE_CURRENT_SOURCE_DIR}/tests/cli_test.py
        $<TARGET_FILE:demo_streamwc>
        -v
)
add_test(NAME streamwc_tests COMMAND streamwc_tests)