cmake_minimum_required(VERSION 3.13)
project(depixelize)

set(CMAKE_CXX_STANDARD 20)
add_compile_options(
    -Wall
    -Wextra
    -Wpedantic
    -Wsequence-point
    -Wnarrowing
)

option(OUTPUT_PROFILE_INFO "Instructs libdepixelize to output profile info to the standard error output" OFF)
if(OUTPUT_PROFILE_INFO)
    add_definitions(-DLIBDEPIXELIZE_WITH_PROFILING)
endif()

find_package(PkgConfig REQUIRED)
find_package(2Geom REQUIRED)
if(NOT TARGET GTKmm::GTKmm)
    pkg_check_modules(GTKMM REQUIRED IMPORTED_TARGET gtkmm-4.0)
    add_library(GTKmm::GTKmm ALIAS PkgConfig::GTKMM)
endif()

add_library(depixelize STATIC)
target_sources(depixelize
    PRIVATE
        include/depixelize/depixelize.h
        include/depixelize/splines.h

        src/depixelize/depixelize.cpp

        src/depixelize/colorspace.h
        src/depixelize/curvature.h
        src/depixelize/homogeneoussplines.h
        src/depixelize/integral.h
        src/depixelize/iterator.h
        src/depixelize/optimization.h
        src/depixelize/pixelgraph.h
        src/depixelize/point.h
        src/depixelize/simplifiedvoronoi.h
        src/depixelize/splines-impl.h
)
target_link_libraries(depixelize
    PUBLIC
        2Geom::2geom
        GTKmm::GTKmm
)
target_include_directories(depixelize
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/include
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/include/depixelize
        ${CMAKE_CURRENT_SOURCE_DIR}/src/depixelize
)
add_library(Depixelize::Depixelize ALIAS depixelize)

if(PROJECT_IS_TOP_LEVEL)
    add_subdirectory(src/tracer)
endif()
