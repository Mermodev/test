cmake_minimum_required(VERSION 3.20)

project(MyGame LANGUAGES CXX)

option(USE_CXX20 "Use C++20 instead of the C++17 baseline" OFF)

if(USE_CXX20)
    set(CMAKE_CXX_STANDARD 20)
else()
    set(CMAKE_CXX_STANDARD 17)
endif()

set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS ON)

add_executable(MyGame
    source/main.cpp
)

target_include_directories(MyGame PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/source
)

if(WIN32)
    target_compile_definitions(MyGame PRIVATE PLATFORM_WINDOWS=1)
elseif(UNIX AND NOT APPLE)
    target_compile_definitions(MyGame PRIVATE PLATFORM_LINUX=1)
elseif(APPLE)
    target_compile_definitions(MyGame PRIVATE PLATFORM_MACOS=1)
endif()
