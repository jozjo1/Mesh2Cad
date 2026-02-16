#pragma once

#include <Eigen/Core>
#include <Eigen/Geometry>
#include <cstdint>
#include <vector>
#include <string>
#include <optional>
#include <memory>
#include <array>

namespace m2c {

using Vec3f = Eigen::Vector3f;
using Vec3d = Eigen::Vector3d;
using Vec4f = Eigen::Vector4f;
using Mat3f = Eigen::Matrix3f;
using Mat3d = Eigen::Matrix3d;
using Index = uint32_t;

struct Triangle {
    Index v[3];
};

enum class SurfaceType {
    Unknown,
    Plane,
    Cylinder,
    Sphere,
    Cone,
    Torus,
    Freeform
};

inline const char* surfaceTypeName(SurfaceType t) {
    switch (t) {
        case SurfaceType::Plane:    return "Plane";
        case SurfaceType::Cylinder: return "Cylinder";
        case SurfaceType::Sphere:   return "Sphere";
        case SurfaceType::Cone:     return "Cone";
        case SurfaceType::Torus:    return "Torus";
        case SurfaceType::Freeform: return "Freeform";
        default:                    return "Unknown";
    }
}

enum class PipelineStageId {
    Import = 0,
    Preprocess,
    Analyze,
    Segment,
    Detect,
    Fit,
    BuildBRep,
    Heal,
    Validate,
    Export,
    COUNT
};

inline const char* stageName(PipelineStageId id) {
    switch (id) {
        case PipelineStageId::Import:     return "Import";
        case PipelineStageId::Preprocess: return "Preprocess";
        case PipelineStageId::Analyze:    return "Analyze";
        case PipelineStageId::Segment:    return "Segment";
        case PipelineStageId::Detect:     return "Detect";
        case PipelineStageId::Fit:        return "Fit";
        case PipelineStageId::BuildBRep:  return "Build B-Rep";
        case PipelineStageId::Heal:       return "Heal";
        case PipelineStageId::Validate:   return "Validate";
        case PipelineStageId::Export:     return "Export";
        default:                          return "Unknown";
    }
}

} // namespace m2c
