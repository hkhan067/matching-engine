cmake_minimum_required(VERSION 4.3.2)

project(matching_engine)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(matching_engine
    src/main.cpp
    src/OrderBook.cpp
    src/Order.cpp
    src/Trade.cpp
)

target_include_directories(matching_engine PRIVATE include)