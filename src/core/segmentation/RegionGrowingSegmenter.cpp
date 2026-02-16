#include "RegionGrowingSegmenter.h"
#include "common/Logger.h"
#include <queue>
#include <algorithm>
#include <cmath>
#include <limits>
#include <numeric>
#include <unordered_map>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

namespace m2c {

Result<std::shared_ptr<SegmentationResult>> RegionGrowingSegmenter::segment(
    const MeshData& mesh, const SegmentationConfig& config, ProgressReporter* progress)
{
    if (mesh.faceCount() == 0) {
        return Result<std::shared_ptr<SegmentationResult>>::failure(
            {Error::Code::SegmentationFailed, "Empty mesh", ""});
    }

    if (!mesh.adjacencyBuilt) {
        return Result<std::shared_ptr<SegmentationResult>>::failure(
            {Error::Code::SegmentationFailed, "Mesh adjacency not built", ""});
    }

    if (mesh.meanCurvature.empty()) {
        return Result<std::shared_ptr<SegmentationResult>>::failure(
            {Error::Code::SegmentationFailed, "Curvature not computed. Run MeshAnalyzer first.", ""});
    }

    const float maxAngleRad = config.maxDihedralAngleDeg * static_cast<float>(M_PI) / 180.0f;
    const size_t nf = mesh.faceCount();
    constexpr Index NONE = std::numeric_limits<Index>::max();

    auto result = std::make_shared<SegmentationResult>();
    result->faceRegionMap.assign(nf, -1);

    // Compute per-face average curvature (average of vertex curvatures)
    std::vector<float> faceCurvature(nf, 0.0f);
    for (Index fi = 0; fi < static_cast<Index>(nf); ++fi) {
        const auto& f = mesh.faces[fi];
        float curv = 0.0f;
        for (int j = 0; j < 3; ++j) {
            curv += std::abs(mesh.meanCurvature[f.v[j]]);
        }
        faceCurvature[fi] = curv / 3.0f;
    }

    // Sort faces by curvature (ascending) to seed from flattest regions first
    std::vector<Index> sortedFaces(nf);
    std::iota(sortedFaces.begin(), sortedFaces.end(), 0);
    std::sort(sortedFaces.begin(), sortedFaces.end(),
        [&](Index a, Index b) { return faceCurvature[a] < faceCurvature[b]; });

    // Precompute face normals to avoid recomputing in inner loop
    std::vector<Vec3f> faceNormals(nf);
    for (Index fi = 0; fi < static_cast<Index>(nf); ++fi) {
        faceNormals[fi] = mesh.faceNormal(fi);
    }

    int nextRegionId = 0;
    size_t assignedFaces = 0;  // Incremental counter for progress

    // Region growing
    for (Index seedIdx : sortedFaces) {
        if (result->faceRegionMap[seedIdx] >= 0) continue;  // Already assigned

        // Start a new region from this seed
        FaceRegion region;
        region.regionId = nextRegionId;
        float seedCurv = faceCurvature[seedIdx];

        std::queue<Index> queue;
        queue.push(seedIdx);
        result->faceRegionMap[seedIdx] = nextRegionId;
        region.faceIndices.push_back(seedIdx);

        while (!queue.empty()) {
            Index current = queue.front();
            queue.pop();

            // Check all three neighbors
            for (int e = 0; e < 3; ++e) {
                Index neighbor = mesh.faceNeighbors[current][e];
                if (neighbor == NONE) continue;
                if (result->faceRegionMap[neighbor] >= 0) continue;

                // Check curvature similarity
                float curvDiff = std::abs(faceCurvature[neighbor] - faceCurvature[current]);
                if (curvDiff > config.maxCurvatureDiff) continue;

                // Check dihedral angle (using cached normals)
                float dotN = std::clamp(faceNormals[current].dot(faceNormals[neighbor]), -1.0f, 1.0f);
                float dihedral = std::acos(dotN);
                if (dihedral > maxAngleRad) continue;

                // Accept this face into the region
                result->faceRegionMap[neighbor] = nextRegionId;
                region.faceIndices.push_back(neighbor);
                queue.push(neighbor);
            }
        }

        // Compute region statistics
        region.area = 0.0f;
        double curvSum = 0.0;
        for (Index fi : region.faceIndices) {
            region.area += mesh.faceArea(fi);
            curvSum += faceCurvature[fi];
        }
        region.averageCurvature = static_cast<float>(curvSum / region.faceIndices.size());
        region.label = "Region " + std::to_string(nextRegionId);

        assignedFaces += region.faceIndices.size();
        result->regions.push_back(std::move(region));
        ++nextRegionId;

        if (progress) {
            progress->report(static_cast<float>(assignedFaces) / nf,
                "Segmenting... " + std::to_string(nextRegionId) + " regions");
        }
    }

    M2C_LOG_INFO("Initial segmentation: {} regions", result->regionCount());

    // Merge small regions into adjacent larger ones
    mergeSmallRegions(*result, mesh, config.minRegionFaces);

    M2C_LOG_INFO("After merging: {} regions", result->regionCount());

    // Assign distinct colors
    result->assignColors();

    // Compute boundaries
    result->recomputeBoundaries(mesh);
    result->recomputeAdjacency();

    if (progress) progress->report(1.0f, "Segmentation complete");

    return Result<std::shared_ptr<SegmentationResult>>::success(result);
}

void RegionGrowingSegmenter::mergeSmallRegions(
    SegmentationResult& result, const MeshData& mesh, int minFaces)
{
    constexpr Index NONE = std::numeric_limits<Index>::max();
    bool changed = true;

    while (changed) {
        changed = false;

        for (int ri = 0; ri < result.regionCount(); ++ri) {
            auto& region = result.regions[ri];
            if (static_cast<int>(region.faceIndices.size()) >= minFaces) continue;

            // Find the best adjacent region to merge into
            std::unordered_map<int, int> neighborRegionCounts;
            for (Index fi : region.faceIndices) {
                for (int e = 0; e < 3; ++e) {
                    Index neighbor = mesh.faceNeighbors[fi][e];
                    if (neighbor == NONE) continue;
                    int neighborRegion = result.faceRegionMap[neighbor];
                    if (neighborRegion != ri && neighborRegion >= 0) {
                        neighborRegionCounts[neighborRegion]++;
                    }
                }
            }

            if (neighborRegionCounts.empty()) continue;

            // Merge into the neighbor with the most shared edges
            int bestNeighbor = -1;
            int bestCount = 0;
            for (const auto& [nri, count] : neighborRegionCounts) {
                if (count > bestCount) {
                    bestCount = count;
                    bestNeighbor = nri;
                }
            }

            if (bestNeighbor >= 0) {
                // Move faces from ri to bestNeighbor
                auto& target = result.regions[bestNeighbor];
                for (Index fi : region.faceIndices) {
                    target.faceIndices.push_back(fi);
                    result.faceRegionMap[fi] = bestNeighbor;
                }
                target.area += region.area;
                region.faceIndices.clear();
                region.area = 0.0f;
                changed = true;
            }
        }

        // Remove empty regions — first record old IDs for remapping
        // Build old regionId → new index mapping
        std::vector<int> oldIds;
        oldIds.reserve(result.regionCount());
        for (const auto& r : result.regions) {
            oldIds.push_back(r.regionId);
        }

        result.regions.erase(
            std::remove_if(result.regions.begin(), result.regions.end(),
                [](const FaceRegion& r) { return r.faceIndices.empty(); }),
            result.regions.end());

        // Build old→new mapping and reindex regions
        std::unordered_map<int, int> idMap;
        for (int i = 0; i < result.regionCount(); ++i) {
            idMap[result.regions[i].regionId] = i;
            result.regions[i].regionId = i;
        }

        // O(n) remap of faceRegionMap
        for (auto& rid : result.faceRegionMap) {
            if (rid >= 0) {
                auto it = idMap.find(rid);
                if (it != idMap.end()) rid = it->second;
            }
        }
    }
}

} // namespace m2c
