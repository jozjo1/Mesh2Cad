#include "SurfaceFitter.h"
#include "common/Logger.h"

namespace m2c {

Result<std::vector<FittingResult>> SurfaceFitter::fit(
    const MeshData& mesh,
    const SegmentationResult& segmentation,
    const std::vector<ShapeCandidate>& candidates,
    const FittingConfig& config,
    ProgressReporter* progress)
{
    std::vector<FittingResult> results;
    AnalyticFitter analyticFitter;
    NurbsFitter nurbsFitter;

    for (size_t i = 0; i < candidates.size(); ++i) {
        const auto& candidate = candidates[i];
        int ri = candidate.regionId;

        if (progress) {
            progress->report(static_cast<float>(i) / candidates.size(),
                "Fitting surface for region " + std::to_string(ri));
        }

        // Extract region points
        const auto& region = segmentation.regions[ri];
        std::vector<Vec3d> points;
        std::vector<Vec3d> normals;

        for (Index fi : region.faceIndices) {
            const auto& f = mesh.faces[fi];
            for (int j = 0; j < 3; ++j) {
                points.push_back(mesh.vertices[f.v[j]].cast<double>());
                if (mesh.hasNormals()) {
                    normals.push_back(mesh.normals[f.v[j]].cast<double>());
                }
            }
        }

        // Extract boundary loops as Vec3d
        std::vector<std::vector<Vec3d>> boundaries;
        for (const auto& loop : region.boundaryLoops) {
            std::vector<Vec3d> bloop;
            for (Index vi : loop) {
                bloop.push_back(mesh.vertices[vi].cast<double>());
            }
            boundaries.push_back(std::move(bloop));
        }

        FittingResult result;
        result.regionId = ri;
        result.boundaryLoops = boundaries;

        switch (candidate.type) {
            case SurfaceType::Plane:
                result = analyticFitter.fitPlane(
                    std::get<PlaneParams>(candidate.params), points, boundaries);
                break;
            case SurfaceType::Cylinder:
                result = analyticFitter.fitCylinder(
                    std::get<CylinderParams>(candidate.params), points, boundaries);
                break;
            case SurfaceType::Sphere:
                result = analyticFitter.fitSphere(
                    std::get<SphereParams>(candidate.params), points, boundaries);
                break;
            case SurfaceType::Cone:
                result = analyticFitter.fitCone(
                    std::get<ConeParams>(candidate.params), points, boundaries);
                break;
            case SurfaceType::Torus:
                result = analyticFitter.fitTorus(
                    std::get<TorusParams>(candidate.params), points, boundaries);
                break;
            case SurfaceType::Freeform:
            default:
                result = nurbsFitter.fitFreeform(points, normals, boundaries, config);
                break;
        }

        result.regionId = ri;
        result.type = candidate.type;
        result.boundaryLoops = boundaries;

        if (result.isValid()) {
            M2C_LOG_INFO("Fitted region {} as {} (RMS={:.4f})",
                ri, surfaceTypeName(result.type), result.rmsError);
        } else {
            M2C_LOG_WARN("Failed to fit surface for region {}", ri);
        }

        results.push_back(std::move(result));
    }

    if (progress) progress->report(1.0f, "Fitting complete");
    return Result<std::vector<FittingResult>>::success(results);
}

} // namespace m2c
