cmake_minimum_required(VERSION 3.18)

project(MobileAudioEngine LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(BUILD_ANDROID "Build Android backend" OFF)
option(BUILD_IOS "Build iOS backend" OFF)
option(BUILD_TESTS "Build test applications" OFF)

add_subdirectory(core)

if(BUILD_ANDROID)
    add_subdirectory(platform/android)
endif()

if(BUILD_TESTS)
    add_subdirectory(tools/latency_test)
endif()

message(STATUS "Mobile Audio Engine Configuration:")
message(STATUS "  C++ Standard: ${CMAKE_CXX_STANDARD}")
message(STATUS "  Build Type: ${CMAKE_BUILD_TYPE}")
message(STATUS "  Android Backend: ${BUILD_ANDROID}")
message(STATUS "  iOS Backend: ${BUILD_IOS}")