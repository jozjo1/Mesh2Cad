#include "Pipeline.h"
#include "common/Logger.h"

#include <cassert>

#include "mesh/MeshImporter.h"
#include "mesh/MeshPreprocessor.h"
#include "mesh/MeshAnalyzer.h"
#include "segmentation/RegionGrowingSegmenter.h"
#include "detection/PrimitiveDetector.h"
#include "fitting/SurfaceFitter.h"
#include "brep/BRepBuilder.h"
#include "brep/TopologyHealer.h"
#include "brep/EdgeReconstructor.h"
#include "quality/QualityValidator.h"
#include "export/StepExporter.h"

namespace m2c {

// Concrete pipeline stages that delegate to the actual implementations

class ImportStage : public PipelineStage {
public:
    PipelineStageId id() const override { return PipelineStageId::Import; }
    std::string name() const override { return "Import"; }
    bool canExecute(const PipelineContext& ctx) const override {
        return !ctx.config.inputPath.empty();
    }
    Result<void> execute(PipelineContext& ctx) override {
        MeshImporter importer;
        auto result = importer.import(ctx.config.inputPath);
        if (result.isError()) {
            return Result<void>::failure(result.error());
        }
        ctx.mesh = result.value();
        return Result<void>::success();
    }
};

class PreprocessStage : public PipelineStage {
public:
    PipelineStageId id() const override { return PipelineStageId::Preprocess; }
    std::string name() const override { return "Preprocess"; }
    bool canExecute(const PipelineContext& ctx) const override {
        return ctx.mesh != nullptr;
    }
    Result<void> execute(PipelineContext& ctx) override {
        MeshPreprocessor preprocessor;
        auto result = preprocessor.process(*ctx.mesh, ctx.config.preprocess, m_progress);
        if (result.isError()) return Result<void>::failure(result.error());
        return Result<void>::success();
    }
};

class AnalyzeStage : public PipelineStage {
public:
    PipelineStageId id() const override { return PipelineStageId::Analyze; }
    std::string name() const override { return "Analyze"; }
    bool canExecute(const PipelineContext& ctx) const override {
        return ctx.mesh != nullptr;
    }
    Result<void> execute(PipelineContext& ctx) override {
        MeshAnalyzer analyzer;
        return analyzer.analyze(*ctx.mesh, ctx.config.analysis, m_progress);
    }
};

class SegmentStage : public PipelineStage {
public:
    PipelineStageId id() const override { return PipelineStageId::Segment; }
    std::string name() const override { return "Segment"; }
    bool canExecute(const PipelineContext& ctx) const override {
        return ctx.mesh != nullptr && !ctx.mesh->meanCurvature.empty();
    }
    Result<void> execute(PipelineContext& ctx) override {
        RegionGrowingSegmenter segmenter;
        auto result = segmenter.segment(*ctx.mesh, ctx.config.segmentation, m_progress);
        if (result.isError()) return Result<void>::failure(result.error());
        ctx.segmentation = result.value();
        return Result<void>::success();
    }
};

class DetectStage : public PipelineStage {
public:
    PipelineStageId id() const override { return PipelineStageId::Detect; }
    std::string name() const override { return "Detect"; }
    bool canExecute(const PipelineContext& ctx) const override {
        return ctx.mesh != nullptr && ctx.segmentation != nullptr;
    }
    Result<void> execute(PipelineContext& ctx) override {
        PrimitiveDetector detector;
        auto result = detector.detect(*ctx.mesh, *ctx.segmentation,
                                       ctx.config.detection, m_progress);
        if (result.isError()) return Result<void>::failure(result.error());
        ctx.detectedShapes = result.value();
        return Result<void>::success();
    }
};

class FitStage : public PipelineStage {
public:
    PipelineStageId id() const override { return PipelineStageId::Fit; }
    std::string name() const override { return "Fit"; }
    bool canExecute(const PipelineContext& ctx) const override {
        return ctx.mesh != nullptr && ctx.segmentation != nullptr &&
               !ctx.detectedShapes.empty();
    }
    Result<void> execute(PipelineContext& ctx) override {
        SurfaceFitter fitter;
        auto result = fitter.fit(*ctx.mesh, *ctx.segmentation,
                                  ctx.detectedShapes, ctx.config.fitting, m_progress);
        if (result.isError()) return Result<void>::failure(result.error());
        ctx.fittedSurfaces = result.value();
        return Result<void>::success();
    }
};

class BuildBRepStage : public PipelineStage {
public:
    PipelineStageId id() const override { return PipelineStageId::BuildBRep; }
    std::string name() const override { return "Build B-Rep"; }
    bool canExecute(const PipelineContext& ctx) const override {
        return ctx.mesh != nullptr && ctx.segmentation != nullptr &&
               !ctx.fittedSurfaces.empty();
    }
    Result<void> execute(PipelineContext& ctx) override {
        BRepBuilder builder;
        auto result = builder.build(ctx.fittedSurfaces, *ctx.segmentation,
                                     *ctx.mesh, ctx.config.brep, m_progress);
        if (result.isError()) return Result<void>::failure(result.error());
        ctx.solidShape = result.value();
        return Result<void>::success();
    }
};

class HealStage : public PipelineStage {
public:
    PipelineStageId id() const override { return PipelineStageId::Heal; }
    std::string name() const override { return "Heal"; }
    bool canExecute(const PipelineContext& ctx) const override {
        return !ctx.solidShape.IsNull();
    }
    Result<void> execute(PipelineContext& ctx) override {
        TopologyHealer healer;
        auto result = healer.heal(ctx.solidShape, ctx.config.brep,
                                   ctx.healingReport, m_progress);
        if (result.isError()) return Result<void>::failure(result.error());
        ctx.solidShape = result.value();
        return Result<void>::success();
    }
};

class ValidateStage : public PipelineStage {
public:
    PipelineStageId id() const override { return PipelineStageId::Validate; }
    std::string name() const override { return "Validate"; }
    bool canExecute(const PipelineContext& ctx) const override {
        return ctx.mesh != nullptr && !ctx.solidShape.IsNull();
    }
    Result<void> execute(PipelineContext& ctx) override {
        QualityValidator validator;
        ctx.deviation = std::make_shared<DeviationMap>();
        *ctx.deviation = validator.computeDeviationMap(*ctx.mesh, ctx.solidShape);
        reportProgress(1.0f, "Validation complete");
        return Result<void>::success();
    }
};

class ExportStage : public PipelineStage {
public:
    PipelineStageId id() const override { return PipelineStageId::Export; }
    std::string name() const override { return "Export"; }
    bool canExecute(const PipelineContext& ctx) const override {
        return !ctx.solidShape.IsNull() && !ctx.config.exportCfg.outputPath.empty();
    }
    Result<void> execute(PipelineContext& ctx) override {
        StepExporter exporter;
        return exporter.exportStep(ctx.solidShape, ctx.config.exportCfg);
    }
};

// Pipeline implementation

Pipeline::Pipeline() {
    m_stages.push_back(std::make_unique<ImportStage>());
    m_stages.push_back(std::make_unique<PreprocessStage>());
    m_stages.push_back(std::make_unique<AnalyzeStage>());
    m_stages.push_back(std::make_unique<SegmentStage>());
    m_stages.push_back(std::make_unique<DetectStage>());
    m_stages.push_back(std::make_unique<FitStage>());
    m_stages.push_back(std::make_unique<BuildBRepStage>());
    m_stages.push_back(std::make_unique<HealStage>());
    m_stages.push_back(std::make_unique<ValidateStage>());
    m_stages.push_back(std::make_unique<ExportStage>());

    // Verify that vector indices match PipelineStageId enum ordinals.
    // If a developer reorders push_backs or enum values, this will catch it.
    assert(m_stages.size() == static_cast<size_t>(PipelineStageId::COUNT)
           && "Stage count does not match PipelineStageId::COUNT");
    for (size_t i = 0; i < m_stages.size(); ++i) {
        assert(static_cast<int>(m_stages[i]->id()) == static_cast<int>(i)
               && "Pipeline stage at wrong index - enum/push_back order mismatch");
    }
}

void Pipeline::setConfig(const PipelineConfig& config) {
    m_ctx.config = config;
}

Result<void> Pipeline::run(PipelineStageId from, PipelineStageId to) {
    m_cancelRequested = false;

    // Validate stage range
    if (static_cast<int>(from) > static_cast<int>(to)) {
        return Result<void>::failure(
            {Error::Code::InvalidArgument,
             "Invalid pipeline range: '" + std::string(stageName(from)) +
             "' must not be after '" + std::string(stageName(to)) + "'",
             ""});
    }

    int fromIdx = static_cast<int>(from);
    int toIdx = static_cast<int>(to);

    for (int i = fromIdx; i <= toIdx && i < static_cast<int>(m_stages.size()); ++i) {
        if (m_cancelRequested) {
            return Result<void>::failure(
                {Error::Code::Cancelled, "Pipeline cancelled by user", ""});
        }

        auto result = runStage(static_cast<PipelineStageId>(i));
        if (result.isError()) {
            return result;
        }
    }

    return Result<void>::success();
}

Result<void> Pipeline::runStage(PipelineStageId stageId) {
    int idx = static_cast<int>(stageId);
    if (idx < 0 || idx >= static_cast<int>(m_stages.size())) {
        return Result<void>::failure(
            {Error::Code::Unknown, "Invalid stage ID", ""});
    }

    auto& stage = m_stages[idx];

    if (!stage->canExecute(m_ctx)) {
        return Result<void>::failure(
            {Error::Code::Unknown,
             "Stage '" + stage->name() + "' cannot execute (missing prerequisites)", ""});
    }

    M2C_LOG_INFO("=== Starting stage: {} ===", stage->name());

    if (m_onStageStart) m_onStageStart(stageId);

    // Set up progress reporting
    ProgressReporter progress;
    if (m_onProgress) {
        progress.setCallback([this, stageId](float frac, const std::string& msg) {
            m_onProgress(stageId, frac, msg);
        });
    }
    stage->setProgressReporter(&progress);
    stage->resetCancel();

    auto result = stage->execute(m_ctx);

    bool success = result.isOk();
    if (success) {
        m_ctx.stageCompleted[idx] = true;
        m_ctx.lastCompletedStage = stageId;
        M2C_LOG_INFO("=== Stage {} complete ===", stage->name());
    } else {
        M2C_LOG_ERROR("=== Stage {} failed: {} ===", stage->name(), result.error().message);
    }

    if (m_onStageComplete) m_onStageComplete(stageId, success);

    return result;
}

void Pipeline::cancel() {
    m_cancelRequested = true;
    for (auto& stage : m_stages) {
        stage->requestCancel();
    }
}

} // namespace m2c
