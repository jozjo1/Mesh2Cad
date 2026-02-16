#pragma once

#include "fitting/FittingResult.h"
#include "segmentation/SegmentationResult.h"
#include "mesh/MeshData.h"
#include "common/Result.h"
#include "common/ProgressReporter.h"

#include <TopoDS_Shape.hxx>
#include <vector>

namespace m2c {

struct BRepConfig {
    float sewingTolerance = 0.01f;
    bool attemptSolidification = true;
    float intersectionTolerance = 1e-4f;
};

class BRepBuilder {
public:
    Result<TopoDS_Shape> build(
        const std::vector<FittingResult>& fittedSurfaces,
        const SegmentationResult& segmentation,
        const MeshData& mesh,
        const BRepConfig& config,
        ProgressReporter* progress = nullptr);

private:
    TopoDS_Face buildFaceFromSurface(const FittingResult& fit,
                                      const MeshData& mesh,
                                      float tolerance);
    TopoDS_Face buildTrimmedFace(const FittingResult& fit, float tolerance);
    TopoDS_Face buildUntrimmedFace(const FittingResult& fit);
};

} // namespace m2c
