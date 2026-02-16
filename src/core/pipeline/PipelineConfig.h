#pragma once

#include "mesh/MeshPreprocessor.h"
#include "mesh/MeshAnalyzer.h"
#include "segmentation/RegionGrowingSegmenter.h"
#include "detection/PrimitiveDetector.h"
#include "fitting/FittingResult.h"
#include "brep/BRepBuilder.h"
#include "export/ExportOptions.h"

namespace m2c {

struct QualityConfig {
    float deviationToleranceBand = 0.1f;
};

struct PipelineConfig {
    std::string inputPath;
    PreprocessConfig preprocess;
    AnalysisConfig analysis;
    SegmentationConfig segmentation;
    DetectionConfig detection;
    FittingConfig fitting;
    BRepConfig brep;
    ExportConfig exportCfg;
    QualityConfig quality;
};

} // namespace m2c
