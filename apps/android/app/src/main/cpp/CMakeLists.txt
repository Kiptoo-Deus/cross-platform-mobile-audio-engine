cmake_minimum_required(VERSION 3.18.1)

project(audioengine)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

get_filename_component(PROJECT_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/../../../../../../" ABSOLUTE)

set(CORE_DIR "${PROJECT_ROOT}/core")
set(PLATFORM_DIR "${PROJECT_ROOT}/platform")

add_library(audio_engine_core
    ${CORE_DIR}/audio_engine.cpp
)

target_include_directories(audio_engine_core PUBLIC
    ${CORE_DIR}
)

add_library(audioengine SHARED
    ${PLATFORM_DIR}/android/android_audio_backend.cpp
    ${PLATFORM_DIR}/android/audio_engine_jni.cpp
)

target_include_directories(audioengine PRIVATE
    ${CORE_DIR}
    ${PLATFORM_DIR}/android
)

target_link_libraries(audioengine
    audio_engine_core
    aaudio
    log
)
