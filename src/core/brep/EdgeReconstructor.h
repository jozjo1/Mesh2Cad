#pragma once

#include "fitting/FittingResult.h"
#include "segmentation/SegmentationResult.h"
#include "common/Types.h"

#include <TopoDS_Edge.hxx>
#include <Geom_Curve.hxx>
#include <vector>
#include <map>

namespace m2c {

struct ReconstructedEdge {
    int region1;
    int region2;
    Handle(Geom_Curve) curve;
    TopoDS_Edge edge;
};

class EdgeReconstructor {
public:
    std::vector<ReconstructedEdge> reconstruct(
        const std::vector<FittingResult>& surfaces,
        const SegmentationResult& segmentation,
        float tolerance);
};

} // namespace m2c
