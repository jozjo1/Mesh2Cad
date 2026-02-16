#pragma once

#include "ExportOptions.h"
#include "common/Result.h"
#include <TopoDS_Shape.hxx>
#include <string>

namespace m2c {

class StepExporter {
public:
    Result<void> exportStep(const TopoDS_Shape& shape,
                             const ExportConfig& config);
};

} // namespace m2c
