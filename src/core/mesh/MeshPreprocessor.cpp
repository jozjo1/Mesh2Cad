#include "MeshPreprocessor.h"
#include "common/Logger.h"

#include <unordered_map>
#include <unordered_set>
#include <queue>
#include <cmath>
#include <algorithm>
#include <numeric>

namespace m2c {

Result<PreprocessStats> MeshPreprocessor::process(
    MeshData& mesh, const PreprocessConfig& config, ProgressReporter* progress)
{
    PreprocessStats stats;
    float step = 0.0f;
    float totalSteps = 5.0f;

    if (progress) progress->report(step / totalSteps, "Starting preprocessing...");

    // 1. Remove degenerate faces
    if (config.removeDegenerate) {
        stats.degenerateRemoved = removeDegenerateFaces(mesh);
        M2C_LOG_INFO("Removed {} degenerate faces", stats.degenerateRemoved);
    }
    step += 1.0f;
    if (progress) progress->report(step / totalSteps, "Merging vertices...");

    // 2. Merge coincident vertices
    if (config.mergeVertexTolerance > 0.0f) {
        stats.verticesMerged = mergeCoincidentVertices(mesh, config.mergeVertexTolerance);
        M2C_LOG_INFO("Merged {} coincident vertices", stats.verticesMerged);
    }
    step += 1.0f;
    if (progress) progress->report(step / totalSteps, "Filling holes...");

    // 3. Fill small holes
    if (config.fillSmallHoles) {
        stats.holesFilled = fillHoles(mesh, config.maxHoleBoundaryEdges);
        M2C_LOG_INFO("Filled {} holes", stats.holesFilled);
    }
    step += 1.0f;
    if (progress) progress->report(step / totalSteps, "Decimating...");

    // 4. Decimation
    stats.facesBeforeDecimate = static_cast<int>(mesh.faceCount());
    if (config.decimate && config.targetFaceRatio < 1.0f) {
        decimateMesh(mesh, config.targetFaceRatio);
    }
    stats.facesAfterDecimate = static_cast<int>(mesh.faceCount());
    step += 1.0f;
    if (progress) progress->report(step / totalSteps, "Smoothing...");

    // 5. Smoothing
    if (config.smooth && config.smoothIterations > 0) {
        smoothMesh(mesh, config.smoothIterations, config.smoothLambda, config.smoothMu);
        M2C_LOG_INFO("Applied {} iterations of Taubin smoothing", config.smoothIterations);
    }

    // Orient normals consistently
    orientNormalsConsistently(mesh);

    // Rebuild adjacency since we may have changed the mesh
    mesh.adjacencyBuilt = false;
    mesh.buildAdjacency();

    if (progress) progress->report(1.0f, "Preprocessing complete");
    return Result<PreprocessStats>::success(stats);
}

int MeshPreprocessor::removeDegenerateFaces(MeshData& mesh) {
    int removed = 0;
    std::vector<Triangle> validFaces;
    validFaces.reserve(mesh.faces.size());

    for (const auto& f : mesh.faces) {
        // Check for duplicate vertex indices
        if (f.v[0] == f.v[1] || f.v[1] == f.v[2] || f.v[0] == f.v[2]) {
            ++removed;
            continue;
        }
        // Check for zero area
        Vec3f ab = mesh.vertices[f.v[1]] - mesh.vertices[f.v[0]];
        Vec3f ac = mesh.vertices[f.v[2]] - mesh.vertices[f.v[0]];
        if (ab.cross(ac).squaredNorm() < 1e-20f) {
            ++removed;
            continue;
        }
        validFaces.push_back(f);
    }

    mesh.faces = std::move(validFaces);
    return removed;
}

int MeshPreprocessor::mergeCoincidentVertices(MeshData& mesh, float tolerance) {
    // Spatial hashing for vertex merging
    const float cellSize = tolerance * 10.0f;
    struct CellKey {
        int x, y, z;
        bool operator==(const CellKey& o) const { return x == o.x && y == o.y && z == o.z; }
    };
    struct CellHash {
        size_t operator()(const CellKey& k) const {
            size_t h = std::hash<int>()(k.x);
            h ^= std::hash<int>()(k.y) + 0x9e3779b9 + (h << 6) + (h >> 2);
            h ^= std::hash<int>()(k.z) + 0x9e3779b9 + (h << 6) + (h >> 2);
            return h;
        }
    };

    std::unordered_map<CellKey, std::vector<Index>, CellHash> grid;
    std::vector<Index> remap(mesh.vertices.size());
    std::iota(remap.begin(), remap.end(), 0);

    const float tolSq = tolerance * tolerance;

    for (Index i = 0; i < static_cast<Index>(mesh.vertices.size()); ++i) {
        const Vec3f& v = mesh.vertices[i];
        CellKey key{
            static_cast<int>(std::floor(v.x() / cellSize)),
            static_cast<int>(std::floor(v.y() / cellSize)),
            static_cast<int>(std::floor(v.z() / cellSize))
        };

        bool merged = false;
        // Check current cell and neighbors
        for (int dx = -1; dx <= 1 && !merged; ++dx) {
            for (int dy = -1; dy <= 1 && !merged; ++dy) {
                for (int dz = -1; dz <= 1 && !merged; ++dz) {
                    CellKey nk{key.x + dx, key.y + dy, key.z + dz};
                    auto it = grid.find(nk);
                    if (it != grid.end()) {
                        for (Index j : it->second) {
                            if ((mesh.vertices[j] - v).squaredNorm() < tolSq) {
                                remap[i] = remap[j];
                                merged = true;
                                break;
                            }
                        }
                    }
                }
            }
        }

        grid[key].push_back(i);
    }

    // Count merges
    int mergedCount = 0;
    for (Index i = 0; i < static_cast<Index>(remap.size()); ++i) {
        if (remap[i] != i) ++mergedCount;
    }

    if (mergedCount > 0) {
        // Compact vertices
        std::vector<Index> compactMap(mesh.vertices.size(), std::numeric_limits<Index>::max());
        std::vector<Vec3f> newVerts;
        std::vector<Vec3f> newNormals;

        for (Index i = 0; i < static_cast<Index>(mesh.vertices.size()); ++i) {
            Index target = remap[i];
            if (compactMap[target] == std::numeric_limits<Index>::max()) {
                compactMap[target] = static_cast<Index>(newVerts.size());
                newVerts.push_back(mesh.vertices[target]);
                if (mesh.hasNormals()) {
                    newNormals.push_back(mesh.normals[target]);
                }
            }
            compactMap[i] = compactMap[target];
        }

        // Remap faces
        for (auto& f : mesh.faces) {
            f.v[0] = compactMap[f.v[0]];
            f.v[1] = compactMap[f.v[1]];
            f.v[2] = compactMap[f.v[2]];
        }

        mesh.vertices = std::move(newVerts);
        mesh.normals = std::move(newNormals);
    }

    return mergedCount;
}

int MeshPreprocessor::fillHoles(MeshData& mesh, int maxBoundaryEdges) {
    mesh.buildAdjacency();

    // Find boundary edges (edges with only one adjacent face)
    constexpr Index NONE = std::numeric_limits<Index>::max();
    std::vector<std::pair<Index, Index>> boundaryEdges;

    for (Index fi = 0; fi < static_cast<Index>(mesh.faces.size()); ++fi) {
        const auto& f = mesh.faces[fi];
        for (int e = 0; e < 3; ++e) {
            if (mesh.faceNeighbors[fi][e] == NONE) {
                Index a = f.v[e];
                Index b = f.v[(e + 1) % 3];
                boundaryEdges.push_back({a, b});
            }
        }
    }

    if (boundaryEdges.empty()) return 0;

    // Build boundary loops
    std::unordered_map<Index, Index> nextVertex;
    for (const auto& [a, b] : boundaryEdges) {
        nextVertex[a] = b;
    }

    int holesFilled = 0;
    std::unordered_set<Index> visited;

    for (const auto& [start, _] : nextVertex) {
        if (visited.count(start)) continue;

        // Trace loop
        std::vector<Index> loop;
        Index current = start;
        while (true) {
            if (visited.count(current)) break;
            visited.insert(current);
            loop.push_back(current);
            auto it = nextVertex.find(current);
            if (it == nextVertex.end()) break;
            current = it->second;
            if (current == start) break;
        }

        if (loop.size() < 3 || loop.size() > static_cast<size_t>(maxBoundaryEdges)) continue;

        // Simple ear-clipping fan triangulation from first vertex
        for (size_t i = 1; i + 1 < loop.size(); ++i) {
            Triangle tri;
            tri.v[0] = loop[0];
            tri.v[1] = loop[i];
            tri.v[2] = loop[i + 1];
            mesh.faces.push_back(tri);
        }
        ++holesFilled;
    }

    mesh.adjacencyBuilt = false;
    return holesFilled;
}

void MeshPreprocessor::decimateMesh(MeshData& mesh, float targetRatio) {
    // Simple vertex-clustering decimation
    // For production quality, use quadric error metric, but this is a reasonable first pass
    size_t targetFaces = static_cast<size_t>(mesh.faceCount() * targetRatio);
    if (mesh.faceCount() <= targetFaces) return;

    Vec3f minPt, maxPt;
    mesh.computeBoundingBox(minPt, maxPt);
    Vec3f diag = maxPt - minPt;

    // Grid resolution based on target reduction
    float factor = std::cbrt(static_cast<float>(targetFaces) / mesh.faceCount());
    int gridRes = std::max(10, static_cast<int>(100 * factor));
    Vec3f cellSize = diag / static_cast<float>(gridRes);

    // Prevent division by zero
    for (int i = 0; i < 3; ++i) {
        if (cellSize[i] < 1e-10f) cellSize[i] = 1.0f;
    }

    // Cluster vertices
    struct CellKey {
        int x, y, z;
        bool operator==(const CellKey& o) const { return x == o.x && y == o.y && z == o.z; }
    };
    struct CellHash {
        size_t operator()(const CellKey& k) const {
            size_t h = std::hash<int>()(k.x);
            h ^= std::hash<int>()(k.y) + 0x9e3779b9 + (h << 6) + (h >> 2);
            h ^= std::hash<int>()(k.z) + 0x9e3779b9 + (h << 6) + (h >> 2);
            return h;
        }
    };

    std::unordered_map<CellKey, std::pair<Vec3f, int>, CellHash> clusters;
    std::vector<CellKey> vertexCell(mesh.vertices.size());

    for (Index i = 0; i < static_cast<Index>(mesh.vertices.size()); ++i) {
        Vec3f rel = mesh.vertices[i] - minPt;
        CellKey key{
            static_cast<int>(rel.x() / cellSize.x()),
            static_cast<int>(rel.y() / cellSize.y()),
            static_cast<int>(rel.z() / cellSize.z())
        };
        vertexCell[i] = key;
        auto& [sum, count] = clusters[key];
        sum += mesh.vertices[i];
        count += 1;
    }

    // Build new vertices
    std::unordered_map<CellKey, Index, CellHash> cellToVertex;
    std::vector<Vec3f> newVerts;
    for (auto& [key, val] : clusters) {
        cellToVertex[key] = static_cast<Index>(newVerts.size());
        newVerts.push_back(val.first / static_cast<float>(val.second));
    }

    // Remap faces, removing degenerate ones
    std::vector<Triangle> newFaces;
    for (const auto& f : mesh.faces) {
        Triangle tri;
        tri.v[0] = cellToVertex[vertexCell[f.v[0]]];
        tri.v[1] = cellToVertex[vertexCell[f.v[1]]];
        tri.v[2] = cellToVertex[vertexCell[f.v[2]]];
        if (tri.v[0] != tri.v[1] && tri.v[1] != tri.v[2] && tri.v[0] != tri.v[2]) {
            newFaces.push_back(tri);
        }
    }

    mesh.vertices = std::move(newVerts);
    mesh.faces = std::move(newFaces);
    mesh.normals.clear();
    mesh.adjacencyBuilt = false;

    M2C_LOG_INFO("Decimated to {} faces (target ratio: {})", mesh.faceCount(), targetRatio);
}

void MeshPreprocessor::smoothMesh(MeshData& mesh, int iterations, float lambda, float mu) {
    // Taubin smoothing: alternating lambda (shrink) and mu (inflate) steps
    mesh.buildAdjacency();

    for (int iter = 0; iter < iterations; ++iter) {
        float weight = (iter % 2 == 0) ? lambda : mu;

        std::vector<Vec3f> newPositions(mesh.vertices.size());
        for (Index vi = 0; vi < static_cast<Index>(mesh.vertices.size()); ++vi) {
            const auto& neighbors = mesh.vertexFaces[vi];
            if (neighbors.empty()) {
                newPositions[vi] = mesh.vertices[vi];
                continue;
            }

            // Collect unique neighboring vertices
            std::unordered_set<Index> neighborVerts;
            for (Index fi : neighbors) {
                for (int j = 0; j < 3; ++j) {
                    Index nv = mesh.faces[fi].v[j];
                    if (nv != vi) neighborVerts.insert(nv);
                }
            }

            if (neighborVerts.empty()) {
                newPositions[vi] = mesh.vertices[vi];
                continue;
            }

            Vec3f laplacian = Vec3f::Zero();
            for (Index nv : neighborVerts) {
                laplacian += mesh.vertices[nv];
            }
            laplacian /= static_cast<float>(neighborVerts.size());
            laplacian -= mesh.vertices[vi];

            newPositions[vi] = mesh.vertices[vi] + weight * laplacian;
        }
        mesh.vertices = std::move(newPositions);
    }
}

void MeshPreprocessor::orientNormalsConsistently(MeshData& mesh) {
    mesh.buildAdjacency();

    const size_t nf = mesh.faces.size();
    constexpr Index NONE = std::numeric_limits<Index>::max();
    std::vector<bool> visited(nf, false);

    // BFS from face 0, propagate consistent orientation
    std::queue<Index> queue;
    queue.push(0);
    visited[0] = true;

    while (!queue.empty()) {
        Index fi = queue.front();
        queue.pop();

        for (int e = 0; e < 3; ++e) {
            Index ni = mesh.faceNeighbors[fi][e];
            if (ni == NONE || visited[ni]) continue;

            // Check if neighbor has consistent winding
            const auto& f = mesh.faces[fi];
            Index a = f.v[e];
            Index b = f.v[(e + 1) % 3];

            const auto& nf_ = mesh.faces[ni];
            // Find shared edge in neighbor
            for (int ne = 0; ne < 3; ++ne) {
                Index na = nf_.v[ne];
                Index nb = nf_.v[(ne + 1) % 3];
                if ((na == a && nb == b) || (na == b && nb == a)) {
                    // If same winding direction (a->b in both), flip neighbor
                    if (na == a && nb == b) {
                        // Same direction = inconsistent, flip
                        std::swap(mesh.faces[ni].v[0], mesh.faces[ni].v[1]);
                    }
                    break;
                }
            }

            visited[ni] = true;
            queue.push(ni);
        }
    }
}

} // namespace m2c
