#include "SurfaceFitter.h"
#include "common/Logger.h"

#include <gp_Pnt.hxx>
#include <GeomPlate_BuildPlateSurface.hxx>
#include <GeomPlate_PointConstraint.hxx>
#include <GeomPlate_CurveConstraint.hxx>
#include <GeomPlate_MakeApprox.hxx>
#include <GeomPlate_Surface.hxx>
#include <Geom_BSplineSurface.hxx>
#include <GeomAPI_ProjectPointOnSurf.hxx>
#include <GeomAPI_PointsToBSplineSurface.hxx>
#include <TColgp_Array1OfPnt.hxx>
#include <TColgp_Array2OfPnt.hxx>
#include <Adaptor3d_CurveOnSurface.hxx>

#include <cmath>
#include <algorithm>

namespace m2c {

FittingResult NurbsFitter::fitFreeform(
    const std::vector<Vec3d>& points,
    const std::vector<Vec3d>& normals,
    const std::vector<std::vector<Vec3d>>& boundaries,
    const FittingConfig& config)
{
    FittingResult result;
    result.type = SurfaceType::Freeform;

    if (points.size() < 4) {
        M2C_LOG_WARN("Too few points ({}) for NURBS fitting", points.size());
        return result;
    }

    try {
        // Use GeomPlate_BuildPlateSurface for unconstrained point fitting
        GeomPlate_BuildPlateSurface builder(
            config.nurbsMaxDegree,
            config.plateNbPtsOnCurve,
            config.plateNbIterations);

        // Add point constraints (subsample if too many for performance)
        const size_t maxConstraints = 5000;
        size_t step = std::max(size_t(1), points.size() / maxConstraints);

        int constraintCount = 0;
        for (size_t i = 0; i < points.size(); i += step) {
            gp_Pnt pt(points[i].x(), points[i].y(), points[i].z());
            Handle(GeomPlate_PointConstraint) pc =
                new GeomPlate_PointConstraint(pt, 0);  // order 0 = position only
            builder.Add(pc);
            ++constraintCount;
        }

        M2C_LOG_DEBUG("NURBS fitting with {} point constraints", constraintCount);

        // Perform the plate surface construction
        builder.Perform();

        if (!builder.IsDone()) {
            M2C_LOG_WARN("GeomPlate_BuildPlateSurface failed");
            return result;
        }

        Handle(GeomPlate_Surface) plateSurface = builder.Surface();

        // Approximate the plate surface with a BSpline
        Standard_Real tolerance = static_cast<Standard_Real>(config.nurbsTolerance);
        GeomPlate_MakeApprox approx(
            plateSurface,
            tolerance,
            config.nurbsMaxSegments,
            config.nurbsMaxDegree,
            tolerance,  // dmax
            0           // CritOrder
        );

        result.surface = approx.Surface();

        if (result.surface.IsNull()) {
            M2C_LOG_WARN("GeomPlate_MakeApprox returned null surface");
            return result;
        }

        // Compute fitting errors
        double sumSq = 0.0;
        double maxD = 0.0;
        int validCount = 0;

        for (size_t i = 0; i < points.size(); i += step) {
            gp_Pnt pt(points[i].x(), points[i].y(), points[i].z());
            try {
                GeomAPI_ProjectPointOnSurf proj(pt, result.surface);
                if (proj.NbPoints() > 0) {
                    double d = proj.LowerDistance();
                    sumSq += d * d;
                    maxD = std::max(maxD, d);
                    ++validCount;
                }
            } catch (...) {
                // Skip projection failures
            }
        }

        if (validCount > 0) {
            result.rmsError = static_cast<float>(std::sqrt(sumSq / validCount));
            result.maxError = static_cast<float>(maxD);
        }

        // Compute parameter bounds
        Handle(Geom_BSplineSurface) bspline =
            Handle(Geom_BSplineSurface)::DownCast(result.surface);
        if (!bspline.IsNull()) {
            bspline->Bounds(result.uMin, result.uMax, result.vMin, result.vMax);
        }

        M2C_LOG_INFO("NURBS fit: {} constraints, RMS={:.4f}, max={:.4f}",
            constraintCount, result.rmsError, result.maxError);

    } catch (const Standard_Failure& e) {
        M2C_LOG_ERROR("OCCT exception in NURBS fitting: {}", e.GetMessageString());
        result.surface = nullptr;
    } catch (const std::exception& e) {
        M2C_LOG_ERROR("Exception in NURBS fitting: {}", e.what());
        result.surface = nullptr;
    }

    return result;
}

} // namespace m2c
