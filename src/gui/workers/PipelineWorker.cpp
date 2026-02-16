#include "PipelineWorker.h"

namespace m2c::gui {

PipelineWorker::PipelineWorker(m2c::Pipeline* pipeline, QObject* parent)
    : QObject(parent)
    , m_pipeline(pipeline)
{
    // Wire pipeline callbacks to Qt signals
    m_pipeline->onStageStart([this](m2c::PipelineStageId stage) {
        emit stageStarted(stage);
    });

    m_pipeline->onStageComplete([this](m2c::PipelineStageId stage, bool success) {
        QString errorMsg;
        if (!success) {
            // The pipeline context may have error info
        }
        emit stageCompleted(stage, success, errorMsg);
    });

    m_pipeline->onProgress([this](m2c::PipelineStageId stage, float frac, const std::string& msg) {
        emit progressUpdated(stage, frac, QString::fromStdString(msg));
    });
}

void PipelineWorker::runFullPipeline() {
    auto result = m_pipeline->run(m2c::PipelineStageId::Import, m2c::PipelineStageId::Export);
    emit pipelineFinished(result.isOk());
}

void PipelineWorker::runStage(m2c::PipelineStageId stage) {
    auto result = m_pipeline->runStage(stage);
    emit pipelineFinished(result.isOk());
}

void PipelineWorker::runRange(m2c::PipelineStageId from, m2c::PipelineStageId to) {
    auto result = m_pipeline->run(from, to);
    emit pipelineFinished(result.isOk());
}

void PipelineWorker::cancel() {
    m_pipeline->cancel();
}

} // namespace m2c::gui
