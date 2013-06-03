project(libdepixelize)

cmake_minimum_required(VERSION 2.8)
find_package(PkgConfig REQUIRED)

pkg_check_modules(GDKMM REQUIRED gdkmm-2.4)

add_subdirectory(src)
