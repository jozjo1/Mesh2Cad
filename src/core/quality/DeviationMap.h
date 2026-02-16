#pragma once

#include "common/Types.h"
#include <vector>

namespace m2c {

struct DeviationMap {
    std::vector<float> perVertexDeviation;  // signed distance per mesh vertex
    float maxDeviation = 0.0f;
    float meanDeviation = 0.0f;
    float rmsDeviation = 0.0f;
    float percentWithinBand = 0.0f;
    float toleranceBand = 0.1f;

    // Color map: deviation -> RGB color for visualization
    Vec3f colorForDeviation(float deviation) const;
};

struct QualityReport {
    // Geometric deviation
    float maxDeviation = 0.0f;
    float meanDeviation = 0.0f;
    float rmsDeviation = 0.0f;
    float percentWithinBand = 0.0f;

    // Topology checks
    bool isValidSolid = false;
    bool isClosed = false;
    int freeEdgeCount = 0;
    int faceCount = 0;
    int edgeCount = 0;
    int vertexCount = 0;

    // Volume comparison
    float meshVolume = 0.0f;
    float brepVolume = 0.0f;
    float volumeDiffPercent = 0.0f;

    // Surface area comparison
    float meshArea = 0.0f;
    float brepArea = 0.0f;
    float areaDiffPercent = 0.0f;
};

} // namespace m2c
