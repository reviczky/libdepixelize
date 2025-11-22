pkg_check_modules(POPT REQUIRED IMPORTED_TARGET popt)

add_executable(depixelize-tracer)
set_target_properties(depixelize-tracer PROPERTIES OUTPUT_NAME "depixelize")

target_sources(depixelize-tracer PRIVATE
    main.cpp
)

target_link_libraries(depixelize-tracer
    PUBLIC
        Depixelize::Depixelize
        PkgConfig::POPT
)

install(TARGETS depixelize-tracer)
