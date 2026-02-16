#pragma once

#include "common/Types.h"
#include <Geom_Surface.hxx>
#include <TopoDS_Face.hxx>
#include <Standard_Handle.hxx>
#include <vector>

namespace m2c {

struct FittingResult {
    int regionId = -1;
    SurfaceType type = SurfaceType::Unknown;
    Handle(Geom_Surface) surface;
    TopoDS_Face face;  // filled after BRep construction
    float rmsError = 0.0f;
    float maxError = 0.0f;

    double uMin = 0.0, uMax = 0.0;
    double vMin = 0.0, vMax = 0.0;

    std::vector<std::vector<Vec3d>> boundaryLoops;

    bool isValid() const { return !surface.IsNull(); }
};

struct FittingConfig {
    int lmMaxIterations = 100;
    float lmTolerance = 1e-8f;
    int nurbsMaxDegree = 5;
    int nurbsMaxSegments = 20;
    float nurbsTolerance = 0.1f;
    int plateNbPtsOnCurve = 10;
    int plateNbIterations = 3;
};

} // namespace m2c
