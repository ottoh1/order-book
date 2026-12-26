cmake_minimum_required(VERSION 3.20)
project(order_book CXX)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
add_compile_options(-Wall -Wextra -g -fsanitize=address,undefined)
add_link_options(-fsanitize=address,undefined)

add_library(order_book src/order_book.cpp)
target_include_directories(order_book PUBLIC src)

enable_testing()
add_executable(test_order_book tests/test_order_book.cpp)
target_link_libraries(test_order_book PRIVATE order_book)
add_test(NAME order_book COMMAND test_order_book)