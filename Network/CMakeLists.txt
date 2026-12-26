cmake_minimum_required(VERSION 3.20)
project(Network)

set (CMAKE_CXX_STANDARD 23)
set (CMAKE_CXX_STANDARD_REQUIRED ON)
set (CMAKE_CXX_EXTENSIONS OFF)

ADD_LIBRARY( Network STATIC
    Network.cpp
    TCP/TCP.cpp
    TCP/TCPEndpoint.cpp
    SERP/SERP.cpp
    SERP/SERPEndpoint.cpp
    SERP/SERPID.cpp
    SERP/StatusCodes.cpp)

target_include_directories(Network PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/..)
target_link_libraries(Network PUBLIC Utility)

if (NOT WIN32)
    target_compile_definitions(Network PUBLIC _LINUX)
endif()