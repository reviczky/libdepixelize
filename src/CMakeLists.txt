set(lib_SRC
  kopftracer2011.cpp)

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

# Configure options
option(BUILD_BINARIES
  "Generate binaries (will require popt)" ON
)

if(BUILD_BINARIES)
  add_subdirectory(depixelize-kopf2011)
endif(BUILD_BINARIES)
