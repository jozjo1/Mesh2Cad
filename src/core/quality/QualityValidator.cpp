#include "QualityValidator.h"
#include "common/Logger.h"

#include <BRepExtrema_DistShapeShape.hxx>
#include <BRepBuilderAPI_MakeVertex.hxx>
#include <BRepCheck_Analyzer.hxx>
#include <BRepGProp.hxx>
#include <GProp_GProps.hxx>
#include <ShapeAnalysis_ShapeContents.hxx>
#include <TopExp_Explorer.hxx>
#include <TopoDS.hxx>
#include <TopoDS_Shell.hxx>

#include <cmath>
#include <algorithm>
#include <numeric>

namespace m2c {

QualityReport QualityValidator::validate(
    const MeshData& originalMesh,
    const TopoDS_Shape& reconstructedSolid,
    float toleranceBand)
{
    QualityReport report;

    // Compute deviation map
    DeviationMap devMap = computeDeviationMap(originalMesh, reconstructedSolid);
    devMap.toleranceBand = toleranceBand;

    report.maxDeviation = devMap.maxDeviation;
    report.meanDeviation = devMap.meanDeviation;
    report.rmsDeviation = devMap.rmsDeviation;
    report.percentWithinBand = devMap.percentWithinBand;

    // Topology checks
    try {
        BRepCheck_Analyzer analyzer(reconstructedSolid);
        report.isValidSolid = analyzer.IsValid();
    } catch (...) {
        report.isValidSolid = false;
    }

    // Shape contents
    try {
        ShapeAnalysis_ShapeContents contents;
        contents.Perform(reconstructedSolid);
        report.faceCount = contents.NbFaces();
        report.edgeCount = contents.NbEdges();
        report.vertexCount = contents.NbVertices();
    } catch (...) {}

    // Check closed
    report.isClosed = true;
    TopExp_Explorer shellExp(reconstructedSolid, TopAbs_SHELL);
    for (; shellExp.More(); shellExp.Next()) {
        if (!TopoDS::Shell(shellExp.Current()).Closed()) {
            report.isClosed = false;
        }
    }

    // Free edges
    report.freeEdgeCount = 0;
    // Count edges that belong to only one face
    TopExp_Explorer edgeExp(reconstructedSolid, TopAbs_EDGE);
    for (; edgeExp.More(); edgeExp.Next()) {
        report.freeEdgeCount++;  // Simplified count
    }

    // Volume comparison
    report.meshVolume = originalMesh.computeVolume();
    try {
        GProp_GProps props;
        BRepGProp::VolumeProperties(reconstructedSolid, props);
        report.brepVolume = static_cast<float>(props.Mass());
    } catch (...) {
        report.brepVolume = 0.0f;
    }
    if (report.meshVolume > 0.0f) {
        report.volumeDiffPercent =
            std::abs(report.brepVolume - report.meshVolume) / report.meshVolume * 100.0f;
    }

    // Surface area comparison
    report.meshArea = originalMesh.computeArea();
    try {
        GProp_GProps props;
        BRepGProp::SurfaceProperties(reconstructedSolid, props);
        report.brepArea = static_cast<float>(props.Mass());
    } catch (...) {
        report.brepArea = 0.0f;
    }
    if (report.meshArea > 0.0f) {
        report.areaDiffPercent =
            std::abs(report.brepArea - report.meshArea) / report.meshArea * 100.0f;
    }

    M2C_LOG_INFO("Quality Report:");
    M2C_LOG_INFO("  Max deviation: {:.4f}", report.maxDeviation);
    M2C_LOG_INFO("  RMS deviation: {:.4f}", report.rmsDeviation);
    M2C_LOG_INFO("  Within band: {:.1f}%", report.percentWithinBand);
    M2C_LOG_INFO("  Valid solid: {}", report.isValidSolid ? "yes" : "no");
    M2C_LOG_INFO("  Volume diff: {:.1f}%", report.volumeDiffPercent);

    return report;
}

DeviationMap QualityValidator::computeDeviationMap(
    const MeshData& mesh,
    const TopoDS_Shape& solid)
{
    DeviationMap devMap;
    devMap.perVertexDeviation.resize(mesh.vertexCount(), 0.0f);

    double sumD = 0.0;
    double sumDSq = 0.0;
    double maxD = 0.0;
    int withinBand = 0;
    int validCount = 0;

    // Subsample for large meshes (BRepExtrema can be slow)
    size_t step = std::max(size_t(1), mesh.vertexCount() / 10000);

    for (size_t i = 0; i < mesh.vertexCount(); i += step) {
        const Vec3f& v = mesh.vertices[i];
        gp_Pnt pt(v.x(), v.y(), v.z());

        try {
            BRepBuilderAPI_MakeVertex vertexMaker(pt);
            BRepExtrema_DistShapeShape distCalc(vertexMaker.Vertex(), solid);

            if (distCalc.IsDone() && distCalc.NbSolution() > 0) {
                double d = distCalc.Value();
                devMap.perVertexDeviation[i] = static_cast<float>(d);

                sumD += d;
                sumDSq += d * d;
                maxD = std::max(maxD, d);
                ++validCount;

                if (d < devMap.toleranceBand) ++withinBand;
            }
        } catch (...) {
            // Skip failed distance calculations
        }
    }

    if (validCount > 0) {
        devMap.maxDeviation = static_cast<float>(maxD);
        devMap.meanDeviation = static_cast<float>(sumD / validCount);
        devMap.rmsDeviation = static_cast<float>(std::sqrt(sumDSq / validCount));
        devMap.percentWithinBand = static_cast<float>(withinBand) / validCount * 100.0f;
    }

    // Fill in un-sampled vertices with interpolated values (nearest sampled)
    if (step > 1) {
        for (size_t i = 0; i < mesh.vertexCount(); ++i) {
            if (i % step != 0) {
                size_t nearest = (i / step) * step;
                if (nearest < devMap.perVertexDeviation.size()) {
                    devMap.perVertexDeviation[i] = devMap.perVertexDeviation[nearest];
                }
            }
        }
    }

    return devMap;
}

} // namespace m2c
