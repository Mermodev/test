cmake_minimum_required(VERSION 3.16)

project(CallOfTheVoid LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

option(BUILD_TESTING "Build the engine test suite" ON)

if(CMAKE_BUILD_TYPE STREQUAL "")
    set(CMAKE_BUILD_TYPE Debug CACHE STRING "Build type" FORCE)
endif()

set(PROJECT_SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/source")

add_library(engine INTERFACE)
target_include_directories(engine INTERFACE
    ${CMAKE_CURRENT_SOURCE_DIR}/source
)
target_compile_features(engine INTERFACE cxx_std_17)

target_compile_options(engine INTERFACE
    $<$<CXX_COMPILER_ID:GNU,Clang>:-Wall;-Wextra;-Wpedantic>
    $<$<CXX_COMPILER_ID:MSVC>:/W4>
)

if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
    include(${CMAKE_CURRENT_SOURCE_DIR}/cmake/Linux.cmake)
elseif(CMAKE_SYSTEM_NAME STREQUAL "Windows")
    include(${CMAKE_CURRENT_SOURCE_DIR}/cmake/Windows.cmake)
elseif(CMAKE_SYSTEM_NAME STREQUAL "Darwin")
    include(${CMAKE_CURRENT_SOURCE_DIR}/cmake/MacOS.cmake)
else()
    message(FATAL_ERROR "Unsupported platform: ${CMAKE_SYSTEM_NAME}")
endif()

add_executable(call-of-the-void main.cpp)
target_link_libraries(call-of-the-void PRIVATE engine ${PLATFORM_LIBRARIES})

if(DEFINED PLATFORM_DEFINITIONS)
    target_compile_definitions(call-of-the-void PRIVATE ${PLATFORM_DEFINITIONS})
endif()

add_custom_command(TARGET call-of-the-void POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
            ${CMAKE_CURRENT_SOURCE_DIR}/assets
            $<TARGET_FILE_DIR:call-of-the-void>/assets
    COMMENT "Copying assets because you cant really play without them can you?"
)

include(CTest)

if(BUILD_TESTING)
    add_executable(engine_tests tests/test_main.cpp)
    target_link_libraries(engine_tests PRIVATE engine)
    add_test(NAME engine_tests COMMAND engine_tests)
endif()

if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
    add_executable(enemy_test source/enemy_temp/main.cpp)
    target_link_libraries(enemy_test PRIVATE engine ${PLATFORM_LIBRARIES})

    add_executable(train_data source/game/enemy/train/TrainData.cpp)
    target_link_libraries(train_data PRIVATE engine)
    add_executable(train_policy source/game/enemy/train/TrainPolicy.cpp)
    target_link_libraries(train_policy PRIVATE engine)
    add_executable(tune_ai source/game/enemy/train/TuneAi.cpp)
    target_link_libraries(tune_ai PRIVATE engine)

    if(BUILD_TESTING)
        add_executable(enemy_smoke_test source/enemy_temp/SmokeTest.cpp)
        target_link_libraries(enemy_smoke_test PRIVATE engine)
        add_test(NAME enemy_smoke_test COMMAND enemy_smoke_test WORKING_DIRECTORY ${CMAKE_BINARY_DIR})
    endif()
endif()
