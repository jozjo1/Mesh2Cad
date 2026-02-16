#pragma once

#include "common/Types.h"
#include <variant>
#include <vector>

namespace m2c {

struct PlaneParams {
    Vec3d point;
    Vec3d normal;
};

struct CylinderParams {
    Vec3d axisPoint;
    Vec3d axisDir;
    double radius;
};

struct SphereParams {
    Vec3d center;
    double radius;
};

struct ConeParams {
    Vec3d apex;
    Vec3d axisDir;
    double halfAngle;  // radians
};

struct TorusParams {
    Vec3d center;
    Vec3d axisDir;
    double majorRadius;
    double minorRadius;
};

using PrimitiveParams = std::variant<
    PlaneParams,
    CylinderParams,
    SphereParams,
    ConeParams,
    TorusParams
>;

struct ShapeCandidate {
    int regionId = -1;
    SurfaceType type = SurfaceType::Unknown;
    PrimitiveParams params;
    float inlierRatio = 0.0f;
    float rmsError = 0.0f;
    float bicScore = 0.0f;
    std::vector<Index> inlierFaces;
};

// Number of free parameters for BIC calculation
inline int primitiveParamCount(SurfaceType type) {
    switch (type) {
        case SurfaceType::Plane:    return 4;  // point(3) + normal determined by 1 angle
        case SurfaceType::Sphere:   return 4;  // center(3) + radius
        case SurfaceType::Cylinder: return 7;  // axis point(3) + axis dir(2) + radius
        case SurfaceType::Cone:     return 7;  // apex(3) + axis dir(2) + half angle
        case SurfaceType::Torus:    return 8;  // center(3) + axis(2) + major_r + minor_r
        default: return 0;
    }
}

} // namespace m2c
