add_executable(mesh2cad_cli
    main.cpp
)

target_include_directories(mesh2cad_cli PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/..
)

target_link_libraries(mesh2cad_cli
    PRIVATE
        mesh2cad_core
)
