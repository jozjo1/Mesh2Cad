#pragma once

#include <QObject>
#include "core/pipeline/Pipeline.h"

namespace m2c::gui {

class PipelineWorker : public QObject {
    Q_OBJECT
public:
    explicit PipelineWorker(m2c::Pipeline* pipeline, QObject* parent = nullptr);

public slots:
    void runFullPipeline();
    void runStage(m2c::PipelineStageId stage);
    void runRange(m2c::PipelineStageId from, m2c::PipelineStageId to);
    void cancel();

signals:
    void stageStarted(m2c::PipelineStageId stage);
    void stageCompleted(m2c::PipelineStageId stage, bool success, QString errorMsg);
    void progressUpdated(m2c::PipelineStageId stage, float fraction, QString message);
    void pipelineFinished(bool success);

private:
    m2c::Pipeline* m_pipeline;
};

} // namespace m2c::gui
