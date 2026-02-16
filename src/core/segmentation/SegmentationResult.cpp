#include "SegmentationResult.h"
#include <algorithm>
#include <cmath>
#include <unordered_set>
#include <limits>

namespace m2c {

void SegmentationResult::mergeRegions(int regionA, int regionB) {
    if (regionA == regionB) return;
    if (regionA < 0 || regionA >= regionCount()) return;
    if (regionB < 0 || regionB >= regionCount()) return;

    // Merge B into A
    auto& rA = regions[regionA];
    auto& rB = regions[regionB];

    for (Index fi : rB.faceIndices) {
        rA.faceIndices.insert(fi);
        faceRegionMap[fi] = regionA;
    }

    rA.area += rB.area;

    // Remove region B
    regions.erase(regions.begin() + regionB);

    // Fix region IDs
    for (int i = 0; i < regionCount(); ++i) {
        regions[i].regionId = i;
    }
    for (auto& rid : faceRegionMap) {
        if (rid == regionB) rid = regionA;
        else if (rid > regionB) --rid;
    }

    recomputeAdjacency();
}

void SegmentationResult::splitRegion(int regionId, const std::set<Index>& facesForNewRegion) {
    if (regionId < 0 || regionId >= regionCount()) return;

    FaceRegion newRegion;
    newRegion.regionId = regionCount();
    newRegion.faceIndices = facesForNewRegion;

    auto& oldRegion = regions[regionId];
    for (Index fi : facesForNewRegion) {
        oldRegion.faceIndices.erase(fi);
        faceRegionMap[fi] = newRegion.regionId;
    }

    regions.push_back(std::move(newRegion));
    assignColors();
    recomputeAdjacency();
}

void SegmentationResult::reassignFaces(const std::set<Index>& faces, int targetRegionId) {
    if (targetRegionId < 0 || targetRegionId >= regionCount()) return;

    for (Index fi : faces) {
        int oldRegion = faceRegionMap[fi];
        if (oldRegion >= 0 && oldRegion < regionCount()) {
            regions[oldRegion].faceIndices.erase(fi);
        }
        regions[targetRegionId].faceIndices.insert(fi);
        faceRegionMap[fi] = targetRegionId;
    }

    // Remove empty regions
    regions.erase(
        std::remove_if(regions.begin(), regions.end(),
            [](const FaceRegion& r) { return r.faceIndices.empty(); }),
        regions.end());

    // Reindex
    for (int i = 0; i < regionCount(); ++i) {
        regions[i].regionId = i;
    }
    for (auto& rid : faceRegionMap) {
        for (int i = 0; i < regionCount(); ++i) {
            if (regions[i].faceIndices.count(static_cast<Index>(&rid - faceRegionMap.data()))) {
                rid = i;
                break;
            }
        }
    }
}

void SegmentationResult::recomputeBoundaries(const MeshData& mesh) {
    for (auto& region : regions) {
        region.boundaryLoops.clear();

        // Find boundary edges of this region
        std::unordered_map<uint64_t, std::pair<Index, Index>> boundaryEdgeMap;
        constexpr Index NONE = std::numeric_limits<Index>::max();

        for (Index fi : region.faceIndices) {
            const auto& f = mesh.faces[fi];
            for (int e = 0; e < 3; ++e) {
                Index a = f.v[e];
                Index b = f.v[(e + 1) % 3];
                Index neighbor = mesh.faceNeighbors[fi][e];

                bool isBoundary = (neighbor == NONE) ||
                                  (faceRegionMap[neighbor] != region.regionId);

                if (isBoundary) {
                    uint64_t key = (static_cast<uint64_t>(a) << 32) | b;
                    boundaryEdgeMap[key] = {a, b};
                }
            }
        }

        // Chain boundary edges into loops
        std::unordered_map<Index, Index> nextVert;
        for (const auto& [_, edge] : boundaryEdgeMap) {
            nextVert[edge.first] = edge.second;
        }

        std::unordered_set<Index> visited;
        for (const auto& [start, _] : nextVert) {
            if (visited.count(start)) continue;

            std::vector<Index> loop;
            Index current = start;
            while (!visited.count(current)) {
                visited.insert(current);
                loop.push_back(current);
                auto it = nextVert.find(current);
                if (it == nextVert.end()) break;
                current = it->second;
            }

            if (loop.size() >= 3) {
                region.boundaryLoops.push_back(std::move(loop));
            }
        }
    }
}

void SegmentationResult::recomputeAdjacency() {
    regionAdjacency.clear();
    std::set<std::pair<int, int>> adjacencySet;

    for (size_t fi = 0; fi < faceRegionMap.size(); ++fi) {
        int r1 = faceRegionMap[fi];
        // Would need mesh adjacency to find neighboring face regions
        // This is a simplified version that iterates all region pairs
    }

    // Build from region face sets
    for (int i = 0; i < regionCount(); ++i) {
        for (int j = i + 1; j < regionCount(); ++j) {
            // Two regions are adjacent if they share boundary vertices
            // (simplified check)
            adjacencySet.insert({i, j});
        }
    }

    regionAdjacency.assign(adjacencySet.begin(), adjacencySet.end());
}

void SegmentationResult::assignColors() {
    // Generate distinct colors using golden ratio hue spacing
    const float goldenRatio = 0.618033988749895f;
    float hue = 0.0f;

    for (auto& region : regions) {
        // HSV to RGB with S=0.7, V=0.9
        float h = hue * 6.0f;
        int i = static_cast<int>(std::floor(h));
        float f = h - i;
        float s = 0.7f, v = 0.9f;
        float p = v * (1 - s);
        float q = v * (1 - s * f);
        float t = v * (1 - s * (1 - f));

        switch (i % 6) {
            case 0: region.color = Vec3f(v, t, p); break;
            case 1: region.color = Vec3f(q, v, p); break;
            case 2: region.color = Vec3f(p, v, t); break;
            case 3: region.color = Vec3f(p, q, v); break;
            case 4: region.color = Vec3f(t, p, v); break;
            case 5: region.color = Vec3f(v, p, q); break;
        }

        hue = std::fmod(hue + goldenRatio, 1.0f);
    }
}

} // namespace m2c
