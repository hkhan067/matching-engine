cmake_minimum_required(VERSION 3.20)

project(matching_engine VERSION 1.2.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_executable(matching_engine
    src/main.cpp
    src/OrderBook.cpp
    src/Order.cpp
    src/Trade.cpp
)

target_include_directories(matching_engine PRIVATE include)

if(MSVC)
    target_compile_options(matching_engine PRIVATE /W4)
else()
    target_compile_options(matching_engine PRIVATE -Wall -Wextra -Wpedantic)
endif()
