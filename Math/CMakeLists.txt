cmake_minimum_required(VERSION 3.20)
project(Math)

set (CMAKE_CXX_STANDARD 23)
set (CMAKE_CXX_STANDARD_REQUIRED ON)
set (CMAKE_CXX_EXTENSIONS OFF)

ADD_LIBRARY( Math STATIC
    BoundingBox.cpp
    Vec.cpp
    VecJson.cpp
    VectorAlgorithms.cpp)

target_include_directories(Math PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/..)
target_link_libraries(Math PUBLIC Utility)

if (NOT WIN32)
    target_compile_definitions(Math PUBLIC _LINUX)
endif()