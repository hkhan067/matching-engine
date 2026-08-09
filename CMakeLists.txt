cmake_minimum_required(VERSION 3.20)

project(matching_engine VERSION 1.2.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(matching_engine_core
    src/OrderBook.cpp
    src/Order.cpp
    src/Trade.cpp
)

target_include_directories(matching_engine_core PUBLIC include)

add_executable(matching_engine src/main.cpp)
target_link_libraries(matching_engine PRIVATE matching_engine_core)

if(MSVC)
    target_compile_options(matching_engine_core PRIVATE /W4)
    target_compile_options(matching_engine PRIVATE /W4)
else()
    target_compile_options(matching_engine_core PRIVATE -Wall -Wextra -Wpedantic)
    target_compile_options(matching_engine PRIVATE -Wall -Wextra -Wpedantic)
endif()

include(CTest)

if(BUILD_TESTING)
    add_executable(order_book_tests tests/OrderBookTests.cpp)
    target_link_libraries(order_book_tests PRIVATE matching_engine_core)

    if(MSVC)
        target_compile_options(order_book_tests PRIVATE /W4)
    else()
        target_compile_options(order_book_tests PRIVATE -Wall -Wextra -Wpedantic)
    endif()

    add_test(NAME order_book_tests COMMAND order_book_tests)
endif()
