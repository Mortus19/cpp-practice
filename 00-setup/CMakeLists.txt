add_library(sumLib STATIC src/algoSum.cpp)
target_include_directories(sumLib PUBLIC include)

add_executable(demo_sum src/main.cpp)
target_link_libraries(demo_sum PRIVATE sumLib)

find_package(GTest REQUIRED)

add_executable(sum_tests tests/test.cpp)
target_link_libraries(sum_tests PRIVATE sumLib GTest::gtest_main)

add_test(NAME sum_tests COMMAND sum_tests)