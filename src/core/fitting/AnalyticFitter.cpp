#include "SurfaceFitter.h"
#include "common/Logger.h"

#include <gp_Pln.hxx>
#include <gp_Ax3.hxx>
#include <gp_Dir.hxx>
#include <gp_Pnt.hxx>
#include <gp_Cylinder.hxx>
#include <gp_Sphere.hxx>
#include <gp_Cone.hxx>
#include <gp_Torus.hxx>
#include <Geom_Plane.hxx>
#include <Geom_CylindricalSurface.hxx>
#include <Geom_SphericalSurface.hxx>
#include <Geom_ConicalSurface.hxx>
#include <Geom_ToroidalSurface.hxx>
#include <GeomAPI_ProjectPointOnSurf.hxx>

#include <cmath>
#include <algorithm>
#include <limits>

namespace m2c {

namespace {

// Compute RMS and max error of points against an OCCT surface
void computeFitErrors(const Handle(Geom_Surface)& surface,
                      const std::vector<Vec3d>& points,
                      float& rmsError, float& maxError)
{
    double sumSq = 0.0;
    double maxD = 0.0;

    for (const auto& p : points) {
        gp_Pnt pt(p.x(), p.y(), p.z());
        GeomAPI_ProjectPointOnSurf proj(pt, surface);
        if (proj.NbPoints() > 0) {
            double d = proj.LowerDistance();
            sumSq += d * d;
            maxD = std::max(maxD, d);
        }
    }

    rmsError = static_cast<float>(std::sqrt(sumSq / std::max(points.size(), size_t(1))));
    maxError = static_cast<float>(maxD);
}

// Compute parameter domain from boundary points
void computeParameterBounds(const Handle(Geom_Surface)& surface,
                             const std::vector<Vec3d>& points,
                             double& uMin, double& uMax,
                             double& vMin, double& vMax)
{
    uMin = std::numeric_limits<double>::max();
    uMax = std::numeric_limits<double>::lowest();
    vMin = std::numeric_limits<double>::max();
    vMax = std::numeric_limits<double>::lowest();

    for (const auto& p : points) {
        gp_Pnt pt(p.x(), p.y(), p.z());
        GeomAPI_ProjectPointOnSurf proj(pt, surface);
        if (proj.NbPoints() > 0) {
            double u, v;
            proj.LowerDistanceParameters(u, v);
            uMin = std::min(uMin, u);
            uMax = std::max(uMax, u);
            vMin = std::min(vMin, v);
            vMax = std::max(vMax, v);
        }
    }
}

gp_Ax3 makeAxis(const Vec3d& origin, const Vec3d& direction) {
    gp_Pnt pnt(origin.x(), origin.y(), origin.z());
    gp_Dir dir(direction.x(), direction.y(), direction.z());
    return gp_Ax3(pnt, dir);
}

} // anonymous namespace

FittingResult AnalyticFitter::fitPlane(const PlaneParams& params,
                                        const std::vector<Vec3d>& points,
                                        const std::vector<std::vector<Vec3d>>& boundaries)
{
    FittingResult result;
    result.type = SurfaceType::Plane;

    gp_Pnt origin(params.point.x(), params.point.y(), params.point.z());
    gp_Dir normal(params.normal.x(), params.normal.y(), params.normal.z());
    gp_Pln plane(origin, normal);

    result.surface = new Geom_Plane(plane);
    computeFitErrors(result.surface, points, result.rmsError, result.maxError);
    computeParameterBounds(result.surface, points, result.uMin, result.uMax, result.vMin, result.vMax);

    M2C_LOG_DEBUG("Fitted plane: normal=({:.3f},{:.3f},{:.3f}), RMS={:.4f}",
        params.normal.x(), params.normal.y(), params.normal.z(), result.rmsError);

    return result;
}

FittingResult AnalyticFitter::fitCylinder(const CylinderParams& params,
                                            const std::vector<Vec3d>& points,
                                            const std::vector<std::vector<Vec3d>>& boundaries)
{
    FittingResult result;
    result.type = SurfaceType::Cylinder;

    gp_Ax3 ax = makeAxis(params.axisPoint, params.axisDir);
    result.surface = new Geom_CylindricalSurface(ax, params.radius);

    computeFitErrors(result.surface, points, result.rmsError, result.maxError);
    computeParameterBounds(result.surface, points, result.uMin, result.uMax, result.vMin, result.vMax);

    M2C_LOG_DEBUG("Fitted cylinder: radius={:.3f}, RMS={:.4f}", params.radius, result.rmsError);

    return result;
}

FittingResult AnalyticFitter::fitSphere(const SphereParams& params,
                                          const std::vector<Vec3d>& points,
                                          const std::vector<std::vector<Vec3d>>& boundaries)
{
    FittingResult result;
    result.type = SurfaceType::Sphere;

    gp_Pnt center(params.center.x(), params.center.y(), params.center.z());
    gp_Ax3 ax(center, gp_Dir(0, 0, 1));
    result.surface = new Geom_SphericalSurface(ax, params.radius);

    computeFitErrors(result.surface, points, result.rmsError, result.maxError);
    computeParameterBounds(result.surface, points, result.uMin, result.uMax, result.vMin, result.vMax);

    M2C_LOG_DEBUG("Fitted sphere: radius={:.3f}, center=({:.3f},{:.3f},{:.3f}), RMS={:.4f}",
        params.radius, params.center.x(), params.center.y(), params.center.z(), result.rmsError);

    return result;
}

FittingResult AnalyticFitter::fitCone(const ConeParams& params,
                                        const std::vector<Vec3d>& points,
                                        const std::vector<std::vector<Vec3d>>& boundaries)
{
    FittingResult result;
    result.type = SurfaceType::Cone;

    gp_Ax3 ax = makeAxis(params.apex, params.axisDir);
    // OCCT cone needs reference radius at the origin of the local coordinate system
    // For a cone with apex at origin, the radius at the axis point is 0
    double refRadius = 0.0;
    result.surface = new Geom_ConicalSurface(ax, params.halfAngle, refRadius);

    computeFitErrors(result.surface, points, result.rmsError, result.maxError);
    computeParameterBounds(result.surface, points, result.uMin, result.uMax, result.vMin, result.vMax);

    M2C_LOG_DEBUG("Fitted cone: halfAngle={:.3f} deg, RMS={:.4f}",
        params.halfAngle * 180.0 / 3.14159265, result.rmsError);

    return result;
}

FittingResult AnalyticFitter::fitTorus(const TorusParams& params,
                                         const std::vector<Vec3d>& points,
                                         const std::vector<std::vector<Vec3d>>& boundaries)
{
    FittingResult result;
    result.type = SurfaceType::Torus;

    gp_Ax3 ax = makeAxis(params.center, params.axisDir);
    result.surface = new Geom_ToroidalSurface(ax, params.majorRadius, params.minorRadius);

    computeFitErrors(result.surface, points, result.rmsError, result.maxError);
    computeParameterBounds(result.surface, points, result.uMin, result.uMax, result.vMin, result.vMax);

    M2C_LOG_DEBUG("Fitted torus: major={:.3f}, minor={:.3f}, RMS={:.4f}",
        params.majorRadius, params.minorRadius, result.rmsError);

    return result;
}

} // namespace m2c
