cmake_minimum_required(VERSION 3.20)
project(Utility)

set (CMAKE_CXX_STANDARD 23)
set (CMAKE_CXX_STANDARD_REQUIRED ON)
set (CMAKE_CXX_EXTENSIONS OFF)

ADD_LIBRARY( Utility STATIC
    Alignment.cpp
    Animatable.cpp
    AnimationFunctions.cpp
    base64.cpp
    Buffer.cpp
    Formatting.cpp
    Interpolation.cpp
    Json.cpp
    JsonPreprocessing.cpp
    Random.cpp
    Timer.cpp
    Handles/EventHandle.cpp)

target_include_directories(Utility PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/..)

if (NOT WIN32)
    target_compile_definitions(Utility PUBLIC _LINUX)
endif()