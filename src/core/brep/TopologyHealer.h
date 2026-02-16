#pragma once

#include "common/Result.h"
#include "common/ProgressReporter.h"
#include "brep/BRepBuilder.h"

#include <TopoDS_Shape.hxx>
#include <string>

namespace m2c {

struct HealingReport {
    int freeEdgesBefore = 0;
    int freeEdgesAfter = 0;
    int facesFixed = 0;
    int edgesFixed = 0;
    bool isValidSolid = false;
    bool isClosed = false;
};

class TopologyHealer {
public:
    Result<TopoDS_Shape> heal(const TopoDS_Shape& shape,
                               const BRepConfig& config,
                               HealingReport& report,
                               ProgressReporter* progress = nullptr);

private:
    TopoDS_Shape sewShape(const TopoDS_Shape& shape, double tolerance);
    TopoDS_Shape fixShape(const TopoDS_Shape& shape);
    bool validateShape(const TopoDS_Shape& shape, HealingReport& report);
};

} // namespace m2c
