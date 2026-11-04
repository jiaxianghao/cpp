cmake_minimum_required(VERSION 3.18)
project(lib_find_test LANGUAGES CXX)

set(LINK_MODE "FIND" CACHE STRING "FIND, DIRECT or ABSOLUTE")
set(SEARCH_DIRS
    "${CMAKE_CURRENT_SOURCE_DIR}/prebuilt/a/lib;${CMAKE_CURRENT_SOURCE_DIR}/prebuilt/b/lib"
    CACHE STRING "Library directories in search order")

add_executable(app main.cpp)
target_include_directories(app PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/include")

if(LINK_MODE STREQUAL "FIND")
    # Configure time: CMake finds a full path and caches it as DEMO_LIBRARY.
    find_library(DEMO_LIBRARY NAMES path_demo HINTS ${SEARCH_DIRS} REQUIRED)
    message(STATUS "DEMO_LIBRARY = ${DEMO_LIBRARY}")
    target_link_libraries(app PRIVATE "${DEMO_LIBRARY}")
elseif(LINK_MODE STREQUAL "DIRECT")
    # Link time: the linker searches -L directories for -lpath_demo.
    target_link_directories(app PRIVATE ${SEARCH_DIRS})
    target_link_libraries(app PRIVATE path_demo)
elseif(LINK_MODE STREQUAL "ABSOLUTE")
    # Choose a particular file without searching for its name.
    set(DEMO_LIBRARY "${CMAKE_CURRENT_SOURCE_DIR}/prebuilt/b/lib/libpath_demo.a"
        CACHE FILEPATH "Exact library file")
    target_link_libraries(app PRIVATE "${DEMO_LIBRARY}")
else()
    message(FATAL_ERROR "Unknown LINK_MODE: ${LINK_MODE}")
endif()
