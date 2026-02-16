add_executable(mesh2cad_tests
    unit/test_mesh_data.cpp
    unit/test_mesh_importer.cpp
)

target_include_directories(mesh2cad_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/src
)

target_link_libraries(mesh2cad_tests
    PRIVATE
        mesh2cad_core
        GTest::gtest
        GTest::gtest_main
)

include(GoogleTest)
gtest_discover_tests(mesh2cad_tests)
