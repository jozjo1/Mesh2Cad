#pragma once

#include "MeshData.h"
#include "common/Result.h"
#include "common/ProgressReporter.h"

namespace m2c {

struct PreprocessConfig {
    bool removeDegenerate = true;
    float mergeVertexTolerance = 1e-6f;
    bool fillSmallHoles = true;
    int maxHoleBoundaryEdges = 20;
    bool decimate = false;
    float targetFaceRatio = 0.5f;
    bool smooth = false;
    int smoothIterations = 5;
    float smoothLambda = 0.5f;
    float smoothMu = -0.53f;
};

struct PreprocessStats {
    int degenerateRemoved = 0;
    int verticesMerged = 0;
    int holesFilled = 0;
    int facesBeforeDecimate = 0;
    int facesAfterDecimate = 0;
};

class MeshPreprocessor {
public:
    Result<PreprocessStats> process(MeshData& mesh, const PreprocessConfig& config,
                                    ProgressReporter* progress = nullptr);

private:
    int removeDegenerateFaces(MeshData& mesh);
    int mergeCoincidentVertices(MeshData& mesh, float tolerance);
    int fillHoles(MeshData& mesh, int maxBoundaryEdges);
    void decimateMesh(MeshData& mesh, float targetRatio);
    void smoothMesh(MeshData& mesh, int iterations, float lambda, float mu);
    void orientNormalsConsistently(MeshData& mesh);
};

} // namespace m2c
