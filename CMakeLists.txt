cmake_minimum_required(VERSION 3.10.0)

project(executor LANGUAGES CXX)

set(LUAU_BUILD_CLI OFF CACHE BOOL "" FORCE)
set(LUAU_BUILD_TESTS OFF CACHE BOOL "" FORCE)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_subdirectory(include/luau)
add_subdirectory(include/dobby)

add_library(payload SHARED
    src/library/main.cpp
    src/shared/memory.cpp
    src/library/roblox/hooks.cpp
    src/library/execute/execute.cpp
)
target_link_libraries(payload PRIVATE
    Luau.Compiler
    dobby
)

add_executable(injector 
    src/injector/main.cpp
    src/shared/memory.cpp
    src/injector/remote_call.cpp
)

target_include_directories(payload PRIVATE src/shared)
target_include_directories(injector PRIVATE src/shared)

set_target_properties(injector PROPERTIES
    BUILD_RPATH "$ORIGIN"
)