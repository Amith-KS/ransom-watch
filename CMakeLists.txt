cmake_minimum_required(VERSION 3.20)
project(ransom_watch LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(ransom_watch
    src/main.cpp
)
target_include_directories(ransom_watch PRIVATE src)
target_link_libraries(ransom_watch PRIVATE advapi32 tdh wintrust)
target_compile_definitions(ransom_watch PRIVATE UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX)

add_executable(dummy_ransom
    simulator/dummy_ransom.cpp
)
target_compile_definitions(dummy_ransom PRIVATE UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX)

enable_testing()

add_executable(ransom_watch_tests
    tests/test_main.cpp
)
target_include_directories(ransom_watch_tests PRIVATE src)
target_link_libraries(ransom_watch_tests PRIVATE advapi32 tdh wintrust)
target_compile_definitions(ransom_watch_tests PRIVATE UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX)

add_test(NAME ransom_watch_tests COMMAND ransom_watch_tests)