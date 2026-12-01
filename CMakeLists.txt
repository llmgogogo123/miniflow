cmake_minimum_required(VERSION 3.16)
project(miniflow LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(MINIFLOW_SANITIZE "Build with ASan/UBSan" OFF)
option(MINIFLOW_TSAN "Build with TSAN" OFF)

add_library(miniflow_core INTERFACE)
target_include_directories(miniflow_core INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_compile_features(miniflow_core INTERFACE cxx_std_17)

add_executable(miniflow
    src/main.cpp
    src/parser.cpp
    src/graph.cpp
    src/scheduler.cpp
)
target_link_libraries(miniflow PRIVATE miniflow_core)
target_compile_options(miniflow PRIVATE -Wall -Wextra)

if(MINIFLOW_SANITIZE)
  target_compile_options(miniflow PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
  target_link_options(miniflow PRIVATE -fsanitize=address,undefined)
endif()

if(MINIFLOW_TSAN)
  target_compile_options(miniflow PRIVATE -fsanitize=thread -fno-omit-frame-pointer)
  target_link_options(miniflow PRIVATE -fsanitize=thread)
endif()

enable_testing()

add_test(
    NAME cli_test
    COMMAND bash ${CMAKE_CURRENT_SOURCE_DIR}/tests/cli_test.sh
            $<TARGET_FILE:miniflow>
)

set_tests_properties(cli_test PROPERTIES
    WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
)
find_package(Threads REQUIRED)

set(MINIFLOW_TESTS
    test_parser
    test_parse_int
    test_graph
    test_topo
    test_scheduler
    test_scheduler_parallel
    test_scheduler_deps
    test_scheduler_fail
    test_scheduler_timeout
    test_scheduler_priority
)

foreach(test_name IN LISTS MINIFLOW_TESTS)
    add_executable(${test_name}
        tests/${test_name}.cpp
        src/parser.cpp
        src/graph.cpp
        src/scheduler.cpp
    )

    target_link_libraries(${test_name}
        PRIVATE
        miniflow_core
        Threads::Threads
    )

    target_compile_options(${test_name} PRIVATE -Wall -Wextra)

    add_test(NAME ${test_name} COMMAND ${test_name})
endforeach()
add_executable(bench_scheduler
    bench/bench_scheduler.cpp
    src/parser.cpp
    src/graph.cpp
    src/scheduler.cpp
)

target_link_libraries(bench_scheduler
    PRIVATE
    miniflow_core
    Threads::Threads
)

target_compile_options(bench_scheduler PRIVATE
    -O2
    -DNDEBUG
    -Wall
    -Wextra
)