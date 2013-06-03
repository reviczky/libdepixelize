set(depixelize_SRC
  main.cpp)

add_executable(depixelize
  ${depixelize_SRC})

target_link_libraries(depixelize
  ${GDKMM_LIBRARIES}
  ${PROJECT_NAME})
