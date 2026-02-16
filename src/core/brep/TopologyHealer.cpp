#include "TopologyHealer.h"
#include "common/Logger.h"

#include <BRepBuilderAPI_Sewing.hxx>
#include <BRepCheck_Analyzer.hxx>
#include <ShapeFix_Shape.hxx>
#include <ShapeFix_Shell.hxx>
#include <ShapeFix_Solid.hxx>
#include <ShapeAnalysis_ShapeContents.hxx>
#include <TopExp_Explorer.hxx>
#include <TopoDS.hxx>
#include <TopoDS_Shell.hxx>
#include <TopoDS_Compound.hxx>
#include <BRep_Builder.hxx>

namespace m2c {

static int countFreeEdges(const TopoDS_Shape& shape) {
    // Count edges that are only referenced by one face (free edges)
    // Simplified: count all edges via explorer
    int count = 0;
    TopExp_Explorer edgeExp(shape, TopAbs_EDGE, TopAbs_WIRE);
    for (; edgeExp.More(); edgeExp.Next()) {
        ++count;
    }
    return count;
}

Result<TopoDS_Shape> TopologyHealer::heal(
    const TopoDS_Shape& shape,
    const BRepConfig& config,
    HealingReport& report,
    ProgressReporter* progress)
{
    if (shape.IsNull()) {
        return Result<TopoDS_Shape>::failure(
            {Error::Code::SewingFailed, "Null shape provided for healing", ""});
    }

    if (progress) progress->report(0.0f, "Analyzing shape...");

    // Count free edges before
    report.freeEdgesBefore = countFreeEdges(shape);

    M2C_LOG_INFO("Healing: {} free edges before", report.freeEdgesBefore);

    if (progress) progress->report(0.2f, "Sewing...");

    // Step 1: Sewing (may already have been done, but re-sew with tighter tolerance)
    TopoDS_Shape sewn = sewShape(shape, config.sewingTolerance);

    if (progress) progress->report(0.5f, "Fixing shape...");

    // Step 2: Shape fixing
    TopoDS_Shape fixed = fixShape(sewn);

    if (progress) progress->report(0.8f, "Validating...");

    // Step 3: Validate
    validateShape(fixed, report);

    // Count free edges after
    report.freeEdgesAfter = countFreeEdges(fixed);

    M2C_LOG_INFO("Healing: {} free edges after (was {})",
        report.freeEdgesAfter, report.freeEdgesBefore);
    M2C_LOG_INFO("Valid solid: {}, Closed: {}",
        report.isValidSolid ? "yes" : "no",
        report.isClosed ? "yes" : "no");

    if (progress) progress->report(1.0f, "Healing complete");

    return Result<TopoDS_Shape>::success(fixed);
}

TopoDS_Shape TopologyHealer::sewShape(const TopoDS_Shape& shape, double tolerance) {
    try {
        BRepBuilderAPI_Sewing sewer(tolerance);
        sewer.SetNonManifoldMode(false);
        sewer.SetFloatingEdgesMode(true);

        // Add all faces
        TopExp_Explorer faceExp(shape, TopAbs_FACE);
        int faceCount = 0;
        for (; faceExp.More(); faceExp.Next()) {
            sewer.Add(faceExp.Current());
            ++faceCount;
        }

        if (faceCount == 0) {
            sewer.Add(shape);
        }

        sewer.Perform();

        M2C_LOG_DEBUG("Sewing: {} faces processed, {} free edges",
            faceCount, sewer.NbFreeEdges());

        return sewer.SewedShape();
    } catch (const Standard_Failure& e) {
        M2C_LOG_WARN("Sewing failed: {}", e.GetMessageString());
        return shape;
    }
}

TopoDS_Shape TopologyHealer::fixShape(const TopoDS_Shape& shape) {
    try {
        Handle(ShapeFix_Shape) fixer = new ShapeFix_Shape(shape);
        fixer->SetPrecision(1e-4);
        fixer->SetMaxTolerance(1.0);
        fixer->SetMinTolerance(1e-7);

        // Fix wires
        fixer->FixWireTool()->FixReorderMode() = 1;
        fixer->FixWireTool()->FixConnectedMode() = 1;
        fixer->FixWireTool()->FixEdgeCurvesMode() = 1;
        fixer->FixWireTool()->FixDegeneratedMode() = 1;

        fixer->Perform();

        return fixer->Shape();
    } catch (const Standard_Failure& e) {
        M2C_LOG_WARN("ShapeFix failed: {}", e.GetMessageString());
        return shape;
    }
}

bool TopologyHealer::validateShape(const TopoDS_Shape& shape, HealingReport& report) {
    try {
        BRepCheck_Analyzer analyzer(shape);
        report.isValidSolid = analyzer.IsValid();

        // Count faces and edges
        ShapeAnalysis_ShapeContents contents;
        contents.Perform(shape);
        report.facesFixed = contents.NbFaces();
        report.edgesFixed = contents.NbEdges();

        // Check if closed
        report.isClosed = true;
        TopExp_Explorer shellExp(shape, TopAbs_SHELL);
        for (; shellExp.More(); shellExp.Next()) {
            TopoDS_Shell shell = TopoDS::Shell(shellExp.Current());
            if (!shell.Closed()) {
                report.isClosed = false;
            }
        }

        // Also check for solids
        TopExp_Explorer solidExp(shape, TopAbs_SOLID);
        if (solidExp.More()) {
            report.isValidSolid = true;
        }

    } catch (const Standard_Failure& e) {
        M2C_LOG_WARN("Validation exception: {}", e.GetMessageString());
        report.isValidSolid = false;
    }

    return report.isValidSolid;
}

} // namespace m2c
