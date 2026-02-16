#include "BRepBuilder.h"
#include "common/Logger.h"

#include <BRep_Builder.hxx>
#include <BRepBuilderAPI_MakeFace.hxx>
#include <BRepBuilderAPI_MakeEdge.hxx>
#include <BRepBuilderAPI_MakeWire.hxx>
#include <BRepBuilderAPI_Sewing.hxx>
#include <BRepBuilderAPI_MakeSolid.hxx>
#include <TopoDS.hxx>
#include <TopoDS_Shell.hxx>
#include <TopoDS_Solid.hxx>
#include <TopoDS_Compound.hxx>
#include <TopExp_Explorer.hxx>
#include <Geom_BSplineCurve.hxx>
#include <GeomAPI_Interpolate.hxx>
#include <TColgp_HArray1OfPnt.hxx>
#include <ShapeAnalysis_FreeBounds.hxx>
#include <ShapeFix_Shape.hxx>

#include <algorithm>
#include <cmath>

namespace m2c {

Result<TopoDS_Shape> BRepBuilder::build(
    const std::vector<FittingResult>& fittedSurfaces,
    const SegmentationResult& segmentation,
    const MeshData& mesh,
    const BRepConfig& config,
    ProgressReporter* progress)
{
    if (fittedSurfaces.empty()) {
        return Result<TopoDS_Shape>::failure(
            {Error::Code::BRepConstructionFailed, "No fitted surfaces to build from", ""});
    }

    M2C_LOG_INFO("Building B-Rep from {} surfaces", fittedSurfaces.size());

    // Step 1: Build faces from each fitted surface
    std::vector<TopoDS_Face> faces;
    int validCount = 0;

    for (size_t i = 0; i < fittedSurfaces.size(); ++i) {
        const auto& fit = fittedSurfaces[i];

        if (progress) {
            progress->report(static_cast<float>(i) / fittedSurfaces.size() * 0.5f,
                "Building face " + std::to_string(i));
        }

        if (!fit.isValid()) {
            M2C_LOG_WARN("Skipping invalid surface for region {}", fit.regionId);
            continue;
        }

        try {
            TopoDS_Face face = buildFaceFromSurface(fit, mesh, config.intersectionTolerance);
            if (!face.IsNull()) {
                faces.push_back(face);
                ++validCount;
            }
        } catch (const Standard_Failure& e) {
            M2C_LOG_WARN("Failed to build face for region {}: {}",
                fit.regionId, e.GetMessageString());
        }
    }

    if (faces.empty()) {
        return Result<TopoDS_Shape>::failure(
            {Error::Code::BRepConstructionFailed, "No valid faces could be constructed", ""});
    }

    M2C_LOG_INFO("Built {}/{} faces successfully", validCount, fittedSurfaces.size());

    if (progress) progress->report(0.5f, "Sewing faces...");

    // Step 2: Sew faces together
    BRepBuilderAPI_Sewing sewer(static_cast<double>(config.sewingTolerance));
    sewer.SetNonManifoldMode(false);

    for (const auto& face : faces) {
        sewer.Add(face);
    }

    sewer.Perform();
    TopoDS_Shape sewedShape = sewer.SewedShape();

    M2C_LOG_INFO("Sewing complete. Free edges: {}", sewer.NbFreeEdges());

    if (progress) progress->report(0.75f, "Creating solid...");

    // Step 3: Try to create a solid
    TopoDS_Shape resultShape = sewedShape;

    if (config.attemptSolidification) {
        try {
            // Check if we got a shell
            TopExp_Explorer shellExp(sewedShape, TopAbs_SHELL);
            if (shellExp.More()) {
                TopoDS_Shell shell = TopoDS::Shell(shellExp.Current());

                BRepBuilderAPI_MakeSolid solidMaker(shell);
                if (solidMaker.IsDone()) {
                    resultShape = solidMaker.Solid();
                    M2C_LOG_INFO("Successfully created solid");
                } else {
                    M2C_LOG_WARN("Could not create solid from shell, returning shell");
                    resultShape = shell;
                }
            } else {
                M2C_LOG_WARN("Sewing did not produce a shell");
            }
        } catch (const Standard_Failure& e) {
            M2C_LOG_WARN("Solidification failed: {}", e.GetMessageString());
        }
    }

    // Step 4: Shape fixing
    try {
        ShapeFix_Shape fixer(resultShape);
        fixer.Perform();
        resultShape = fixer.Shape();
        M2C_LOG_INFO("Shape fix applied");
    } catch (const Standard_Failure& e) {
        M2C_LOG_WARN("Shape fix failed: {}", e.GetMessageString());
    }

    if (progress) progress->report(1.0f, "B-Rep construction complete");

    return Result<TopoDS_Shape>::success(resultShape);
}

TopoDS_Face BRepBuilder::buildFaceFromSurface(
    const FittingResult& fit, const MeshData& mesh, float tolerance)
{
    // First try to build a trimmed face using boundary loops
    if (!fit.boundaryLoops.empty()) {
        TopoDS_Face face = buildTrimmedFace(fit, tolerance);
        if (!face.IsNull()) return face;
    }

    // Fallback to untrimmed face with parameter bounds
    return buildUntrimmedFace(fit);
}

TopoDS_Face BRepBuilder::buildTrimmedFace(const FittingResult& fit, float tolerance) {
    try {
        // Build wire(s) from boundary loops
        for (const auto& loop : fit.boundaryLoops) {
            if (loop.size() < 3) continue;

            // Interpolate boundary points into a B-spline curve
            Handle(TColgp_HArray1OfPnt) hpts =
                new TColgp_HArray1OfPnt(1, static_cast<int>(loop.size()));
            for (size_t i = 0; i < loop.size(); ++i) {
                hpts->SetValue(static_cast<int>(i + 1),
                    gp_Pnt(loop[i].x(), loop[i].y(), loop[i].z()));
            }

            GeomAPI_Interpolate interpolator(hpts, true, tolerance);  // true = periodic
            interpolator.Perform();

            if (!interpolator.IsDone()) continue;

            Handle(Geom_BSplineCurve) curve = interpolator.Curve();

            BRepBuilderAPI_MakeEdge edgeMaker(curve);
            if (!edgeMaker.IsDone()) continue;

            BRepBuilderAPI_MakeWire wireMaker;
            wireMaker.Add(edgeMaker.Edge());
            if (!wireMaker.IsDone()) continue;

            // Make face with this wire
            BRepBuilderAPI_MakeFace faceMaker(fit.surface, wireMaker.Wire(), true);
            if (faceMaker.IsDone()) {
                return faceMaker.Face();
            }
        }
    } catch (const Standard_Failure& e) {
        M2C_LOG_DEBUG("Trimmed face construction failed: {}", e.GetMessageString());
    }

    return TopoDS_Face();
}

TopoDS_Face BRepBuilder::buildUntrimmedFace(const FittingResult& fit) {
    try {
        double umin = fit.uMin, umax = fit.uMax;
        double vmin = fit.vMin, vmax = fit.vMax;

        // Add small padding to avoid degenerate faces
        double du = (umax - umin) * 0.01;
        double dv = (vmax - vmin) * 0.01;
        if (du < 1e-6) du = 1e-6;
        if (dv < 1e-6) dv = 1e-6;

        BRepBuilderAPI_MakeFace faceMaker(fit.surface,
            umin - du, umax + du,
            vmin - dv, vmax + dv,
            1e-6);

        if (faceMaker.IsDone()) {
            return faceMaker.Face();
        }
    } catch (const Standard_Failure& e) {
        M2C_LOG_DEBUG("Untrimmed face construction failed: {}", e.GetMessageString());
    }

    return TopoDS_Face();
}

} // namespace m2c
