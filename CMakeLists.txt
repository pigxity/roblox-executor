cmake_minimum_required(VERSION 3.10.0)

project(executor LANGUAGES CXX)

set(LUAU_BUILD_CLI OFF CACHE BOOL "" FORCE)
set(LUAU_BUILD_TESTS OFF CACHE BOOL "" FORCE)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_POSITION_INDEPENDENT_CODE ON)
add_subdirectory(include/luau EXCLUDE_FROM_ALL)
set(CMAKE_POSITION_INDEPENDENT_CODE OFF)

add_subdirectory(include/dobby EXCLUDE_FROM_ALL)
add_subdirectory(include/cpp-httplib EXCLUDE_FROM_ALL)

add_library(payload SHARED
    src/library/main.cpp
    src/shared/memory.cpp
    src/library/roblox/hooks.cpp
    src/library/roblox/execution/execution.cpp
)
target_link_libraries(payload PRIVATE
    Luau.Compiler
    Luau.VM
    dobby
    httplib::httplib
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