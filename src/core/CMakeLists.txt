add_library(mesh2cad_core STATIC
    common/Logger.cpp
    mesh/MeshData.cpp
    mesh/MeshImporter.cpp
    mesh/MeshPreprocessor.cpp
    mesh/MeshAnalyzer.cpp
    segmentation/SegmentationResult.cpp
    segmentation/RegionGrowingSegmenter.cpp
    detection/PrimitiveDetector.cpp
    detection/ShapeCandidate.cpp
    fitting/SurfaceFitter.cpp
    fitting/AnalyticFitter.cpp
    fitting/NurbsFitter.cpp
    brep/BRepBuilder.cpp
    brep/TopologyHealer.cpp
    brep/EdgeReconstructor.cpp
    export/StepExporter.cpp
    pipeline/Pipeline.cpp
    pipeline/PipelineConfig.cpp
    quality/QualityValidator.cpp
    quality/DeviationMap.cpp
)

target_include_directories(mesh2cad_core
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}
        ${CMAKE_CURRENT_SOURCE_DIR}/..
        ${OpenCASCADE_INCLUDE_DIR}
)

# OCCT libraries (OCCT 7.8+ reorganized STEP into TKDE/TKDESTEP)
set(OCCT_LIBS
    TKernel TKMath TKG2d TKG3d TKGeomBase TKGeomAlgo
    TKBRep TKTopAlgo TKPrim TKShHealing TKFillet
    TKBO TKBool TKOffset
    TKDE TKDESTEP TKXSBase TKLCAF TKXCAF
    TKMesh
)

target_link_libraries(mesh2cad_core
    PUBLIC
        ${OCCT_LIBS}
        Eigen3::Eigen
        assimp::assimp
        spdlog::spdlog
)

if(OpenMP_CXX_FOUND)
    target_link_libraries(mesh2cad_core PUBLIC OpenMP::OpenMP_CXX)
    target_compile_definitions(mesh2cad_core PUBLIC M2C_HAS_OPENMP)
endif()

if(M2C_USE_PCL)
    target_link_libraries(mesh2cad_core PUBLIC ${PCL_LIBRARIES})
    target_include_directories(mesh2cad_core PUBLIC ${PCL_INCLUDE_DIRS})
endif()

if(M2C_USE_CGAL)
    target_link_libraries(mesh2cad_core PUBLIC CGAL::CGAL)
endif()
