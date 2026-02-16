#pragma once

#include "common/Types.h"
#include <vector>
#include <array>

namespace m2c {

class MeshData {
public:
    // Geometry
    std::vector<Vec3f> vertices;
    std::vector<Triangle> faces;
    std::vector<Vec3f> normals;  // per-vertex

    // Computed attributes (populated by MeshAnalyzer)
    std::vector<float> gaussianCurvature;
    std::vector<float> meanCurvature;
    std::vector<Vec3f> principalDir1;
    std::vector<Vec3f> principalDir2;
    std::vector<float> principalK1;
    std::vector<float> principalK2;

    // Feature edges: pairs of face indices sharing a sharp edge
    std::vector<std::pair<Index, Index>> featureEdges;

    // Adjacency (built on demand)
    std::vector<std::vector<Index>> vertexFaces;
    std::vector<std::array<Index, 3>> faceNeighbors;
    bool adjacencyBuilt = false;

    // Metadata
    std::string sourcePath;
    std::string sourceFormat;

    // Methods
    void buildAdjacency();
    void computeBoundingBox(Vec3f& minPt, Vec3f& maxPt) const;
    float computeVolume() const;
    float computeArea() const;

    size_t faceCount() const { return faces.size(); }
    size_t vertexCount() const { return vertices.size(); }
    bool hasNormals() const { return normals.size() == vertices.size(); }

    Vec3f faceNormal(Index faceIdx) const;
    Vec3f faceCentroid(Index faceIdx) const;
    float faceArea(Index faceIdx) const;
    float dihedralAngle(Index face1, Index face2) const;

    void clear();
};

} // namespace m2c
