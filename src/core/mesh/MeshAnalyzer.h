#pragma once

#include "MeshData.h"
#include "common/Result.h"
#include "common/ProgressReporter.h"

namespace m2c {

struct AnalysisConfig {
    float featureEdgeAngleDeg = 30.0f;
    int curvatureNeighborRings = 2;
};

class MeshAnalyzer {
public:
    Result<void> analyze(MeshData& mesh, const AnalysisConfig& config,
                         ProgressReporter* progress = nullptr);

private:
    void computeVertexNormals(MeshData& mesh);
    void computeCurvature(MeshData& mesh, int neighborRings);
    void detectFeatureEdges(MeshData& mesh, float angleDegrees);
};

} // namespace m2c
