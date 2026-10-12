cmake_minimum_required(VERSION 3.10.0)

project(executor LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(payload SHARED
    src/library/main.cpp
    src/shared/memory.cpp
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