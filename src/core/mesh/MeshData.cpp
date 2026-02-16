#include "MeshData.h"
#include "common/Logger.h"
#include <unordered_map>
#include <cmath>
#include <algorithm>
#include <limits>

namespace m2c {

void MeshData::buildAdjacency() {
    if (adjacencyBuilt) return;

    const size_t nv = vertices.size();
    const size_t nf = faces.size();

    // Build vertex -> faces map
    vertexFaces.resize(nv);
    for (auto& vf : vertexFaces) vf.clear();

    for (Index fi = 0; fi < static_cast<Index>(nf); ++fi) {
        for (int j = 0; j < 3; ++j) {
            vertexFaces[faces[fi].v[j]].push_back(fi);
        }
    }

    // Build face neighbors via shared edges
    // An edge is identified by sorted vertex pair
    struct EdgeKey {
        Index v0, v1;
        bool operator==(const EdgeKey& o) const { return v0 == o.v0 && v1 == o.v1; }
    };
    struct EdgeHash {
        size_t operator()(const EdgeKey& e) const {
            return std::hash<uint64_t>()(
                (static_cast<uint64_t>(e.v0) << 32) | static_cast<uint64_t>(e.v1));
        }
    };

    // Map from edge -> (face index, local edge index within that face)
    std::unordered_map<EdgeKey, std::pair<Index, int>, EdgeHash> edgeMap;

    faceNeighbors.resize(nf);
    constexpr Index NONE = std::numeric_limits<Index>::max();
    for (auto& fn : faceNeighbors) fn.fill(NONE);

    for (Index fi = 0; fi < static_cast<Index>(nf); ++fi) {
        const auto& f = faces[fi];
        for (int e = 0; e < 3; ++e) {
            Index a = f.v[e];
            Index b = f.v[(e + 1) % 3];
            EdgeKey key{std::min(a, b), std::max(a, b)};

            auto it = edgeMap.find(key);
            if (it != edgeMap.end()) {
                // Found the other face sharing this edge
                Index otherFace = it->second.first;
                int otherEdge = it->second.second;
                faceNeighbors[fi][e] = otherFace;
                faceNeighbors[otherFace][otherEdge] = fi;
                edgeMap.erase(it);
            } else {
                edgeMap[key] = {fi, e};
            }
        }
    }

    adjacencyBuilt = true;
    M2C_LOG_DEBUG("Built adjacency: {} vertices, {} faces", nv, nf);
}

void MeshData::computeBoundingBox(Vec3f& minPt, Vec3f& maxPt) const {
    if (vertices.empty()) {
        minPt = maxPt = Vec3f::Zero();
        return;
    }
    minPt = Vec3f::Constant(std::numeric_limits<float>::max());
    maxPt = Vec3f::Constant(std::numeric_limits<float>::lowest());
    for (const auto& v : vertices) {
        minPt = minPt.cwiseMin(v);
        maxPt = maxPt.cwiseMax(v);
    }
}

float MeshData::computeVolume() const {
    // Signed volume via divergence theorem (sum of signed tetrahedra volumes)
    double vol = 0.0;
    for (const auto& f : faces) {
        const Vec3f& a = vertices[f.v[0]];
        const Vec3f& b = vertices[f.v[1]];
        const Vec3f& c = vertices[f.v[2]];
        vol += static_cast<double>(a.dot(b.cross(c))) / 6.0;
    }
    return static_cast<float>(std::abs(vol));
}

float MeshData::computeArea() const {
    double area = 0.0;
    for (Index i = 0; i < static_cast<Index>(faces.size()); ++i) {
        area += static_cast<double>(faceArea(i));
    }
    return static_cast<float>(area);
}

Vec3f MeshData::faceNormal(Index faceIdx) const {
    const auto& f = faces[faceIdx];
    Vec3f ab = vertices[f.v[1]] - vertices[f.v[0]];
    Vec3f ac = vertices[f.v[2]] - vertices[f.v[0]];
    Vec3f n = ab.cross(ac);
    float len = n.norm();
    if (len > 1e-12f) {
        return Vec3f(n / len);
    }
    return Vec3f::UnitZ();
}

Vec3f MeshData::faceCentroid(Index faceIdx) const {
    const auto& f = faces[faceIdx];
    return (vertices[f.v[0]] + vertices[f.v[1]] + vertices[f.v[2]]) / 3.0f;
}

float MeshData::faceArea(Index faceIdx) const {
    const auto& f = faces[faceIdx];
    Vec3f ab = vertices[f.v[1]] - vertices[f.v[0]];
    Vec3f ac = vertices[f.v[2]] - vertices[f.v[0]];
    return ab.cross(ac).norm() * 0.5f;
}

float MeshData::dihedralAngle(Index face1, Index face2) const {
    Vec3f n1 = faceNormal(face1);
    Vec3f n2 = faceNormal(face2);
    float dot = std::clamp(n1.dot(n2), -1.0f, 1.0f);
    return std::acos(dot);
}

void MeshData::clear() {
    vertices.clear();
    faces.clear();
    normals.clear();
    gaussianCurvature.clear();
    meanCurvature.clear();
    principalDir1.clear();
    principalDir2.clear();
    principalK1.clear();
    principalK2.clear();
    featureEdges.clear();
    vertexFaces.clear();
    faceNeighbors.clear();
    adjacencyBuilt = false;
    sourcePath.clear();
    sourceFormat.clear();
}

} // namespace m2c
