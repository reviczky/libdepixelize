project(depixelize-kopf2011)

set(CMAKE_MODULE_PATH ${CMAKE_MODULE_PATH} ${CMAKE_CURRENT_SOURCE_DIR}/cmake)
find_package(POPT REQUIRED)

set(depixelize_SRC
  main.cpp)

include_directories(${POPT_INCLUDE_DIRS})

add_executable(${PROJECT_NAME}
  ${depixelize_SRC})

target_link_libraries(${PROJECT_NAME}
  ${GDKMM_LIBRARIES}
  ${CMAKE_PROJECT_NAME}
  ${POPT_LIBRARY})
