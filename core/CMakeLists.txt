cmake_minimum_required(VERSION 3.18)

project(AudioEngineCore LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(audio_engine_core
    audio_engine.cpp
    audio_engine.h
    audio_types.h
    dsp/dsp_utils.h
)

target_include_directories(audio_engine_core PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
)

if(APPLE)
    target_compile_options(audio_engine_core PRIVATE
        -Wall -Wextra -Wpedantic
        -O3
        -ffast-math
    )
elseif(ANDROID)
    target_compile_options(audio_engine_core PRIVATE
        -Wall -Wextra -Wpedantic
        -O3
        -ffast-math
        -fno-exceptions
    )
endif()
