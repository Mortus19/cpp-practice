add_library(ringBufferLib STATIC src/ringBuffer.cpp)
target_include_directories(ringBufferLib PUBLIC include)

add_executable(demo_ringBuffer src/main.cpp)
target_link_libraries(demo_ringBuffer PRIVATE ringBufferLib)

find_package(GTest REQUIRED)

add_executable(ringBuffer_tests tests/ring_buffer_test.cpp)
target_link_libraries(ringBuffer_tests PRIVATE ringBufferLib GTest::gtest_main)

add_test(NAME ringBuffer_tests COMMAND ringBuffer_tests)