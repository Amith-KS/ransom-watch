cmake_minimum_required(VERSION 3.20)
project(ransom_watch LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(ransom_watch
    src/main.cpp
)
target_include_directories(ransom_watch PRIVATE src)
target_link_libraries(ransom_watch PRIVATE advapi32 tdh)
target_compile_definitions(ransom_watch PRIVATE UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX)

add_executable(dummy_ransom
    simulator/dummy_ransom.cpp
)
target_compile_definitions(dummy_ransom PRIVATE UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX)