cmake_minimum_required(VERSION 3.20)

project(Call_of_the_void LANGUAGES CXX)

option(USE_CXX20 "Use C++20 instead of the C++17 baseline" OFF)

if(USE_CXX20)
    set(CMAKE_CXX_STANDARD 20)
else()
    set(CMAKE_CXX_STANDARD 17)
endif()

set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS ON)

add_executable(Call_of_the_void
    source/main.cpp
)

target_include_directories(Call_of_the_void PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/source
)

if(WIN32)
  target_compile_definitions(Call_of_the_void PRIVATE PLATFORM_WINDOWS=1)
  target_link_libraries(Call_of_the_void PRIVATE user32 gdi32)
elseif(UNIX)
  target_compile_definitions(Call_of_the_void PRIVATE PLATFORM_LINUX=1)
    find_package(X11 REQUIRED)
    target_link_libraries(Call_of_the_void PRIVATE X11::X11)
else()
    message(FATAL_ERROR "Unsupported platform")
endif()
