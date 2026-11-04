cmake_minimum_required(VERSION 3.18)
project(demo_libraries LANGUAGES CXX)

# Build static and shared examples in separate directories.
foreach(variant IN ITEMS a b)
    add_library(demo_${variant} STATIC path_demo.cpp)
    target_include_directories(demo_${variant} PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/../include")
    target_compile_definitions(demo_${variant} PRIVATE LIBRARY_SOURCE="${variant}")
    set_target_properties(demo_${variant} PROPERTIES
        OUTPUT_NAME path_demo
        ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/../prebuilt/${variant}/lib")

    add_library(demo_shared_${variant} SHARED path_demo.cpp)
    target_include_directories(demo_shared_${variant} PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/../include")
    target_compile_definitions(demo_shared_${variant} PRIVATE LIBRARY_SOURCE="${variant}")
    set_target_properties(demo_shared_${variant} PROPERTIES
        OUTPUT_NAME path_demo
        LIBRARY_OUTPUT_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/../prebuilt/shared/${variant}/lib")
endforeach()
