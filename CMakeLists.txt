project(depixelize)

cmake_minimum_required(VERSION 3.0)
find_package(PkgConfig REQUIRED)

set(CMAKE_CXX_STANDARD 17)

pkg_check_modules(GDKMM REQUIRED gdkmm-2.4)
pkg_check_modules(2GEOM REQUIRED 2geom)
pkg_check_modules(GSL REQUIRED gsl)


add_subdirectory(src)
