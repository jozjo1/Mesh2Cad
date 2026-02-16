#pragma once

#include "SegmentationResult.h"
#include "mesh/MeshData.h"
#include "common/Result.h"
#include "common/ProgressReporter.h"

namespace m2c {

struct SegmentationConfig {
    float maxCurvatureDiff = 0.1f;
    float maxDihedralAngleDeg = 15.0f;
    int minRegionFaces = 10;
};

class RegionGrowingSegmenter {
public:
    Result<std::shared_ptr<SegmentationResult>> segment(
        const MeshData& mesh,
        const SegmentationConfig& config,
        ProgressReporter* progress = nullptr);

private:
    void mergeSmallRegions(SegmentationResult& result, const MeshData& mesh, int minFaces);
};

} // namespace m2c
