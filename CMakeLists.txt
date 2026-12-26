cmake_minimum_required(VERSION 3.20)
project(order_book CXX)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
add_compile_options(-Wall -Wextra)

if(NOT CMAKE_BUILD_TYPE STREQUAL "Release")
    add_compile_options(-g -fsanitize=address,undefined)
    add_link_options(-fsanitize=address,undefined)
    add_compile_definitions(_GLIBCXX_DEBUG)
endif()

add_library(order_book src/order_book.cpp)
target_include_directories(order_book PUBLIC src)

enable_testing()
add_executable(test_order_book tests/test_order_book.cpp)
target_link_libraries(test_order_book PRIVATE order_book)
add_test(NAME order_book COMMAND test_order_book)

add_executable(test_random tests/test_random.cpp)
target_link_libraries(test_random PRIVATE order_book)
add_test(NAME random COMMAND test_random)

add_executable(benchmark bench/benchmark.cpp)
target_link_libraries(benchmark PRIVATE order_book)