#pragma once

#include "common/Types.h"
#include "mesh/MeshData.h"
#include <vector>
#include <set>
#include <string>

namespace m2c {

struct FaceRegion {
    int regionId = -1;
    std::set<Index> faceIndices;
    Vec3f color{0.5f, 0.5f, 0.5f};
    SurfaceType detectedType = SurfaceType::Unknown;
    float averageCurvature = 0.0f;
    float area = 0.0f;
    std::string label;
    std::vector<std::vector<Index>> boundaryLoops;
};

class SegmentationResult {
public:
    std::vector<FaceRegion> regions;
    std::vector<int> faceRegionMap;  // face index -> region index
    std::vector<std::pair<int, int>> regionAdjacency;

    void mergeRegions(int regionA, int regionB);
    void splitRegion(int regionId, const std::set<Index>& facesForNewRegion);
    void reassignFaces(const std::set<Index>& faces, int targetRegionId);
    void recomputeBoundaries(const MeshData& mesh);
    void recomputeAdjacency();
    void assignColors();

    int regionCount() const { return static_cast<int>(regions.size()); }
};

} // namespace m2c
