set(lib_SRC
  kopftracer2011.cpp)

#add_definitions(-DBETA_MOTHERFUCKER_ALGORITHM)

link_directories(
  ${GDKMM_LIBRARY_DIRS}
  ${2GEOM_LIBRARY_DIRS})

include_directories(
  ${GDKMM_INCLUDE_DIRS}
  ${2GEOM_INCLUDE_DIRS})

add_library(${PROJECT_NAME}
  ${lib_SRC})

target_link_libraries(${PROJECT_NAME}
  ${GDKMM_LIBRARIES}
  ${2GEOM_LIBRARIES})

add_subdirectory(depixelize)
