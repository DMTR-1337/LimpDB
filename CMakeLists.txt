cmake_minimum_required(VERSION 3.15)

project(LimpDB VERSION 1.0)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(SOURCES
    main.cpp
    src/LimpDB/LimpDB.cpp
    src/Server/Server.cpp
)

include_directories(src/LimpDB)
include_directories(src/Server)

add_executable(limpdb ${SOURCES})

if(WIN32)
    target_link_libraries(limpdb ws2_32)
else()
    find_package(Threads REQUIRED)
    target_link_libraries(limpdb Threads::Threads)
endif()