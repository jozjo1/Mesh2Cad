#pragma once

#include "PipelineStage.h"
#include "PipelineConfig.h"
#include "mesh/MeshData.h"
#include "segmentation/SegmentationResult.h"
#include "detection/ShapeCandidate.h"
#include "fitting/FittingResult.h"
#include "quality/DeviationMap.h"
#include "brep/TopologyHealer.h"

#include <TopoDS_Shape.hxx>
#include <memory>
#include <vector>
#include <functional>

namespace m2c {

struct QualityReport;  // forward

struct PipelineContext {
    // Stage outputs
    std::shared_ptr<MeshData> mesh;
    std::shared_ptr<SegmentationResult> segmentation;
    std::vector<ShapeCandidate> detectedShapes;
    std::vector<FittingResult> fittedSurfaces;
    TopoDS_Shape solidShape;
    HealingReport healingReport;
    std::shared_ptr<DeviationMap> deviation;

    // Configuration
    PipelineConfig config;

    // State tracking
    PipelineStageId lastCompletedStage = PipelineStageId::Import;
    bool stageCompleted[static_cast<int>(PipelineStageId::COUNT)] = {};
};

class Pipeline {
public:
    Pipeline();

    void setConfig(const PipelineConfig& config);
    const PipelineConfig& config() const { return m_ctx.config; }

    Result<void> run(PipelineStageId from, PipelineStageId to);
    Result<void> runStage(PipelineStageId stage);
    void cancel();

    PipelineContext& context() { return m_ctx; }
    const PipelineContext& context() const { return m_ctx; }

    // Callbacks
    using StageStartCallback = std::function<void(PipelineStageId)>;
    using StageCompleteCallback = std::function<void(PipelineStageId, bool success)>;
    using ProgressCallback = std::function<void(PipelineStageId, float, const std::string&)>;

    void onStageStart(StageStartCallback cb) { m_onStageStart = std::move(cb); }
    void onStageComplete(StageCompleteCallback cb) { m_onStageComplete = std::move(cb); }
    void onProgress(ProgressCallback cb) { m_onProgress = std::move(cb); }

private:
    PipelineContext m_ctx;
    std::vector<std::unique_ptr<PipelineStage>> m_stages;
    StageStartCallback m_onStageStart;
    StageCompleteCallback m_onStageComplete;
    ProgressCallback m_onProgress;
    bool m_cancelRequested = false;
};

} // namespace m2c
