#pragma once

#include "DeviationMap.h"
#include "mesh/MeshData.h"
#include "fitting/FittingResult.h"
#include <TopoDS_Shape.hxx>
#include <vector>

namespace m2c {

class QualityValidator {
public:
    QualityReport validate(
        const MeshData& originalMesh,
        const TopoDS_Shape& reconstructedSolid,
        float toleranceBand = 0.1f);

    DeviationMap computeDeviationMap(
        const MeshData& mesh,
        const TopoDS_Shape& solid);
};

} // namespace m2c
