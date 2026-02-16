qt_add_executable(mesh2cad
    main.cpp
    MainWindow.h MainWindow.cpp
    viewer/OcctViewWidget.h viewer/OcctViewWidget.cpp
    viewer/DualViewWidget.h viewer/DualViewWidget.cpp
    panels/ImportPanel.h panels/ImportPanel.cpp
    panels/PipelinePanel.h panels/PipelinePanel.cpp
    panels/SegmentationPanel.h panels/SegmentationPanel.cpp
    panels/ExportPanel.h panels/ExportPanel.cpp
    panels/PropertiesPanel.h panels/PropertiesPanel.cpp
    panels/LogPanel.h panels/LogPanel.cpp
    workers/PipelineWorker.h workers/PipelineWorker.cpp
    workers/ImportWorker.h workers/ImportWorker.cpp
    resources/resources.qrc
)

target_include_directories(mesh2cad PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/..
)

# OCCT visualization libraries
set(OCCT_VIS_LIBS
    TKService TKV3d TKOpenGl TKMeshVS
)

target_link_libraries(mesh2cad
    PRIVATE
        mesh2cad_core
        Qt6::Core Qt6::Gui Qt6::Widgets Qt6::OpenGLWidgets Qt6::Concurrent
        ${OCCT_VIS_LIBS}
)

# Windows-specific: WNT_Window
if(WIN32)
    target_link_libraries(mesh2cad PRIVATE opengl32)
endif()

set_target_properties(mesh2cad PROPERTIES
    WIN32_EXECUTABLE TRUE
)
