cmake_minimum_required(VERSION 3.16)
project(stockroom CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(MSVC)
  add_compile_options(/W4)
else()
  add_compile_options(-Wall -Wextra -Wpedantic)
endif()

add_library(inventory src/inventory.cpp)
target_include_directories(inventory PUBLIC include)

add_executable(stockroom src/main.cpp)
target_link_libraries(stockroom PRIVATE inventory)

enable_testing()
add_executable(test_inventory tests/test_inventory.cpp)
target_link_libraries(test_inventory PRIVATE inventory)
add_test(NAME inventory COMMAND test_inventory)
