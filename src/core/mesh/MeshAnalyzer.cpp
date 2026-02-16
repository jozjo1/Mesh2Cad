#include "MeshAnalyzer.h"
#include "common/Logger.h"
#include <cmath>
#include <unordered_set>
#include <limits>

#ifdef M2C_HAS_OPENMP
#include <omp.h>
#endif

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

namespace m2c {

Result<void> MeshAnalyzer::analyze(MeshData& mesh, const AnalysisConfig& config,
                                    ProgressReporter* progress) {
    mesh.buildAdjacency();

    if (progress) progress->report(0.0f, "Computing vertex normals...");

    // 1. Compute vertex normals if missing
    if (!mesh.hasNormals()) {
        computeVertexNormals(mesh);
    }

    if (progress) progress->report(0.33f, "Computing curvature...");

    // 2. Compute curvature
    computeCurvature(mesh, config.curvatureNeighborRings);

    if (progress) progress->report(0.66f, "Detecting feature edges...");

    // 3. Detect feature edges
    detectFeatureEdges(mesh, config.featureEdgeAngleDeg);

    if (progress) progress->report(1.0f, "Analysis complete");

    M2C_LOG_INFO("Analysis: {} feature edges detected", mesh.featureEdges.size());
    return Result<void>::success();
}

void MeshAnalyzer::computeVertexNormals(MeshData& mesh) {
    mesh.normals.assign(mesh.vertexCount(), Vec3f::Zero());

    // Area-weighted face normal accumulation
    // Note: Not parallelized due to race conditions on shared vertex normals
    for (Index fi = 0; fi < static_cast<Index>(mesh.faceCount()); ++fi) {
        const auto& f = mesh.faces[fi];
        Vec3f ab = mesh.vertices[f.v[1]] - mesh.vertices[f.v[0]];
        Vec3f ac = mesh.vertices[f.v[2]] - mesh.vertices[f.v[0]];
        Vec3f fn = ab.cross(ac);  // magnitude = 2 * area (area weighting)

        mesh.normals[f.v[0]] += fn;
        mesh.normals[f.v[1]] += fn;
        mesh.normals[f.v[2]] += fn;
    }

    // Normalize — parallelizable since each vertex is independent
    const size_t nv = mesh.normals.size();
#ifdef M2C_HAS_OPENMP
    #pragma omp parallel for schedule(static)
#endif
    for (int i = 0; i < static_cast<int>(nv); ++i) {
        float len = mesh.normals[i].norm();
        if (len > 1e-12f) mesh.normals[i] /= len;
        else mesh.normals[i] = Vec3f::UnitZ();
    }
}

void MeshAnalyzer::computeCurvature(MeshData& mesh, int neighborRings) {
    const size_t nv = mesh.vertexCount();
    mesh.gaussianCurvature.resize(nv, 0.0f);
    mesh.meanCurvature.resize(nv, 0.0f);
    mesh.principalK1.resize(nv, 0.0f);
    mesh.principalK2.resize(nv, 0.0f);
    mesh.principalDir1.resize(nv, Vec3f::UnitX());
    mesh.principalDir2.resize(nv, Vec3f::UnitY());

    // Discrete Gaussian curvature via angle deficit
    // Discrete mean curvature via cotangent Laplacian
    // Each vertex is independent — parallelize with OpenMP
#ifdef M2C_HAS_OPENMP
    #pragma omp parallel for schedule(dynamic, 1024)
#endif
    for (int vi = 0; vi < static_cast<int>(nv); ++vi) {
        const auto& adjacentFaces = mesh.vertexFaces[vi];
        if (adjacentFaces.empty()) continue;

        double angleSum = 0.0;
        double mixedArea = 0.0;
        Vec3d laplacian = Vec3d::Zero();

        for (Index fi : adjacentFaces) {
            const auto& f = mesh.faces[fi];

            // Find which vertex in this face is 'vi'
            int localIdx = -1;
            for (int j = 0; j < 3; ++j) {
                if (f.v[j] == static_cast<Index>(vi)) { localIdx = j; break; }
            }
            if (localIdx < 0) continue;

            Index prev = f.v[(localIdx + 2) % 3];
            Index next = f.v[(localIdx + 1) % 3];

            Vec3d vp = mesh.vertices[vi].cast<double>();
            Vec3d pp = mesh.vertices[prev].cast<double>();
            Vec3d np = mesh.vertices[next].cast<double>();

            Vec3d e1 = pp - vp;
            Vec3d e2 = np - vp;

            double e1len = e1.norm();
            double e2len = e2.norm();
            if (e1len < 1e-12 || e2len < 1e-12) continue;

            double cosAngle = std::clamp(e1.dot(e2) / (e1len * e2len), -1.0, 1.0);
            angleSum += std::acos(cosAngle);

            // Voronoi mixed area contribution
            double faceArea = (e1.cross(e2)).norm() * 0.5;
            mixedArea += faceArea / 3.0;

            // Cotangent Laplacian contribution
            // cot of angle at 'prev'
            Vec3d ep1 = vp - pp;
            Vec3d ep2 = np - pp;
            double dotP = ep1.dot(ep2);
            double crossP = ep1.cross(ep2).norm();
            double cotPrev = (crossP > 1e-12) ? dotP / crossP : 0.0;

            // cot of angle at 'next'
            Vec3d en1 = vp - np;
            Vec3d en2 = pp - np;
            double dotN = en1.dot(en2);
            double crossN = en1.cross(en2).norm();
            double cotNext = (crossN > 1e-12) ? dotN / crossN : 0.0;

            laplacian += cotPrev * (np - vp) + cotNext * (pp - vp);
        }

        // Gaussian curvature = (2*pi - angle_sum) / mixed_area
        if (mixedArea > 1e-12) {
            mesh.gaussianCurvature[vi] = static_cast<float>((2.0 * M_PI - angleSum) / mixedArea);
        }

        // Mean curvature = |laplacian| / (4 * mixed_area)
        if (mixedArea > 1e-12) {
            double Hn = laplacian.norm() / (4.0 * mixedArea);
            // Sign from dot with normal
            Vec3d normal = mesh.normals[vi].cast<double>();
            if (laplacian.dot(normal) < 0) Hn = -Hn;
            mesh.meanCurvature[vi] = static_cast<float>(Hn);
        }

        // Principal curvatures from H and K
        float H = mesh.meanCurvature[vi];
        float K = mesh.gaussianCurvature[vi];
        float disc = H * H - K;
        if (disc < 0.0f) disc = 0.0f;
        float sqrtDisc = std::sqrt(disc);
        mesh.principalK1[vi] = H + sqrtDisc;
        mesh.principalK2[vi] = H - sqrtDisc;
    }
}

void MeshAnalyzer::detectFeatureEdges(MeshData& mesh, float angleDegrees) {
    float threshold = angleDegrees * static_cast<float>(M_PI) / 180.0f;
    constexpr Index NONE = std::numeric_limits<Index>::max();

    // Collect feature edges in parallel using thread-local vectors
#ifdef M2C_HAS_OPENMP
    const int nf = static_cast<int>(mesh.faceCount());
    std::vector<std::vector<std::pair<Index, Index>>> threadEdges;

    #pragma omp parallel
    {
        int tid = omp_get_thread_num();
        #pragma omp single
        threadEdges.resize(omp_get_num_threads());

        auto& localEdges = threadEdges[tid];

        #pragma omp for schedule(static)
        for (int fi = 0; fi < nf; ++fi) {
            for (int e = 0; e < 3; ++e) {
                Index ni = mesh.faceNeighbors[fi][e];
                if (ni == NONE || ni < static_cast<Index>(fi)) continue;

                float angle = mesh.dihedralAngle(fi, ni);
                if (angle > threshold) {
                    localEdges.push_back({static_cast<Index>(fi), ni});
                }
            }
        }
    }

    // Merge thread-local results
    mesh.featureEdges.clear();
    for (auto& edges : threadEdges) {
        mesh.featureEdges.insert(mesh.featureEdges.end(), edges.begin(), edges.end());
    }
#else
    mesh.featureEdges.clear();
    for (Index fi = 0; fi < static_cast<Index>(mesh.faceCount()); ++fi) {
        for (int e = 0; e < 3; ++e) {
            Index ni = mesh.faceNeighbors[fi][e];
            if (ni == NONE || ni < fi) continue;

            float angle = mesh.dihedralAngle(fi, ni);
            if (angle > threshold) {
                mesh.featureEdges.push_back({fi, ni});
            }
        }
    }
#endif
}

} // namespace m2c
