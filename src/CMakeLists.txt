set(lib_SRC
  kopftracer2011.cpp)

link_directories(
  ${GDKMM_LIBRARY_DIRS})

include_directories(
  ${GDKMM_INCLUDE_DIRS})

add_library(${PROJECT_NAME}
  ${lib_SRC})

target_link_libraries(${PROJECT_NAME}
  ${GDKMM_LIBRARIES})

add_subdirectory(depixelize)
