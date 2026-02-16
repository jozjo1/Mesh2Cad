#include "EdgeReconstructor.h"
#include "common/Logger.h"

#include <GeomAPI_IntSS.hxx>
#include <BRepBuilderAPI_MakeEdge.hxx>
#include <Geom_Line.hxx>
#include <Geom_Circle.hxx>

namespace m2c {

std::vector<ReconstructedEdge> EdgeReconstructor::reconstruct(
    const std::vector<FittingResult>& surfaces,
    const SegmentationResult& segmentation,
    float tolerance)
{
    std::vector<ReconstructedEdge> edges;

    // For each pair of adjacent regions, compute surface-surface intersection
    for (const auto& [ri, rj] : segmentation.regionAdjacency) {
        if (ri < 0 || ri >= static_cast<int>(surfaces.size())) continue;
        if (rj < 0 || rj >= static_cast<int>(surfaces.size())) continue;

        const auto& s1 = surfaces[ri];
        const auto& s2 = surfaces[rj];

        if (!s1.isValid() || !s2.isValid()) continue;

        try {
            GeomAPI_IntSS intersection(s1.surface, s2.surface,
                                        static_cast<double>(tolerance));

            if (intersection.IsDone()) {
                int numCurves = intersection.NbLines();
                for (int k = 1; k <= numCurves; ++k) {
                    Handle(Geom_Curve) curve = intersection.Line(k);
                    if (curve.IsNull()) continue;

                    BRepBuilderAPI_MakeEdge edgeMaker(curve);
                    if (edgeMaker.IsDone()) {
                        ReconstructedEdge re;
                        re.region1 = ri;
                        re.region2 = rj;
                        re.curve = curve;
                        re.edge = edgeMaker.Edge();
                        edges.push_back(re);
                    }
                }

                if (numCurves > 0) {
                    M2C_LOG_DEBUG("Edge between regions {}-{}: {} curves", ri, rj, numCurves);
                }
            }
        } catch (const Standard_Failure& e) {
            M2C_LOG_DEBUG("Intersection failed for regions {}-{}: {}",
                ri, rj, e.GetMessageString());
        }
    }

    M2C_LOG_INFO("Reconstructed {} edges from {} region pairs",
        edges.size(), segmentation.regionAdjacency.size());

    return edges;
}

} // namespace m2c
