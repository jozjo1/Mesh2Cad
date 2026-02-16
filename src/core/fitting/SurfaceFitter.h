#pragma once

#include "FittingResult.h"
#include "detection/ShapeCandidate.h"
#include "mesh/MeshData.h"
#include "segmentation/SegmentationResult.h"
#include "common/Result.h"
#include "common/ProgressReporter.h"
#include <vector>

namespace m2c {

class SurfaceFitter {
public:
    Result<std::vector<FittingResult>> fit(
        const MeshData& mesh,
        const SegmentationResult& segmentation,
        const std::vector<ShapeCandidate>& candidates,
        const FittingConfig& config,
        ProgressReporter* progress = nullptr);
};

class AnalyticFitter {
public:
    FittingResult fitPlane(const PlaneParams& params,
                           const std::vector<Vec3d>& points,
                           const std::vector<std::vector<Vec3d>>& boundaries);
    FittingResult fitCylinder(const CylinderParams& params,
                               const std::vector<Vec3d>& points,
                               const std::vector<std::vector<Vec3d>>& boundaries);
    FittingResult fitSphere(const SphereParams& params,
                             const std::vector<Vec3d>& points,
                             const std::vector<std::vector<Vec3d>>& boundaries);
    FittingResult fitCone(const ConeParams& params,
                           const std::vector<Vec3d>& points,
                           const std::vector<std::vector<Vec3d>>& boundaries);
    FittingResult fitTorus(const TorusParams& params,
                            const std::vector<Vec3d>& points,
                            const std::vector<std::vector<Vec3d>>& boundaries);
};

class NurbsFitter {
public:
    FittingResult fitFreeform(const std::vector<Vec3d>& points,
                               const std::vector<Vec3d>& normals,
                               const std::vector<std::vector<Vec3d>>& boundaries,
                               const FittingConfig& config);
};

} // namespace m2c
