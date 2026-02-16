#pragma once

#include "ShapeCandidate.h"
#include "mesh/MeshData.h"
#include "segmentation/SegmentationResult.h"
#include "common/Result.h"
#include "common/ProgressReporter.h"
#include <vector>

namespace m2c {

struct DetectionConfig {
    float ransacDistanceThreshold = 0.5f;
    int ransacMaxIterations = 10000;
    float minInlierRatio = 0.85f;
    bool detectPlanes = true;
    bool detectCylinders = true;
    bool detectSpheres = true;
    bool detectCones = true;
    bool detectTori = true;
};

class PrimitiveDetector {
public:
    Result<std::vector<ShapeCandidate>> detect(
        const MeshData& mesh,
        const SegmentationResult& segmentation,
        const DetectionConfig& config,
        ProgressReporter* progress = nullptr);

private:
    // Individual RANSAC detectors
    ShapeCandidate detectPlane(const std::vector<Vec3d>& points,
                               const std::vector<Vec3d>& normals,
                               float threshold, int maxIter);
    ShapeCandidate detectSphere(const std::vector<Vec3d>& points,
                                 const std::vector<Vec3d>& normals,
                                 float threshold, int maxIter);
    ShapeCandidate detectCylinder(const std::vector<Vec3d>& points,
                                   const std::vector<Vec3d>& normals,
                                   float threshold, int maxIter);
    ShapeCandidate detectCone(const std::vector<Vec3d>& points,
                               const std::vector<Vec3d>& normals,
                               float threshold, int maxIter);
    ShapeCandidate detectTorus(const std::vector<Vec3d>& points,
                                const std::vector<Vec3d>& normals,
                                float threshold, int maxIter);

    // BIC-based model selection
    ShapeCandidate selectBestCandidate(const std::vector<ShapeCandidate>& candidates,
                                        int numPoints);

    // Utility
    float computeRMS(const std::vector<Vec3d>& points, const ShapeCandidate& candidate);
    double pointToPlaneDistance(const Vec3d& point, const PlaneParams& plane);
    double pointToSphereDistance(const Vec3d& point, const SphereParams& sphere);
    double pointToCylinderDistance(const Vec3d& point, const CylinderParams& cyl);
    double pointToConeDistance(const Vec3d& point, const ConeParams& cone);
};

} // namespace m2c
