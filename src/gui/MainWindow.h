#pragma once

#include <QMainWindow>
#include <QThread>

#include "viewer/DualViewWidget.h"
#include "panels/ImportPanel.h"
#include "panels/PipelinePanel.h"
#include "panels/SegmentationPanel.h"
#include "panels/ExportPanel.h"
#include "panels/PropertiesPanel.h"
#include "panels/LogPanel.h"
#include "workers/PipelineWorker.h"
#include "workers/ImportWorker.h"

#include "core/pipeline/Pipeline.h"

namespace m2c::gui {

class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit MainWindow(QWidget* parent = nullptr);
    ~MainWindow() override;

private slots:
    void onImportRequested(const QString& filePath);
    void onImportFinished(std::shared_ptr<m2c::MeshData> mesh);
    void onImportFailed(const QString& error);

    void onRunPipeline();
    void onCancelPipeline();

    void onStageStarted(m2c::PipelineStageId stage);
    void onStageCompleted(m2c::PipelineStageId stage, bool success, const QString& error);
    void onProgressUpdated(m2c::PipelineStageId stage, float fraction, const QString& message);
    void onPipelineFinished(bool success);

    void onExportRequested(const QString& outputPath);

private:
    void setupUI();
    void setupMenuBar();
    void setupToolBar();
    void setupDockWidgets();
    void setupWorkerThreads();
    void setupConnections();
    void logMessage(const QString& message, const QString& level = "INFO");
    void updateViewsAfterStage(m2c::PipelineStageId stage);

    // Pipeline
    m2c::Pipeline m_pipeline;

    // GUI Widgets
    DualViewWidget* m_dualView;
    ImportPanel* m_importPanel;
    PipelinePanel* m_pipelinePanel;
    SegmentationPanel* m_segPanel;
    ExportPanel* m_exportPanel;
    PropertiesPanel* m_propsPanel;
    LogPanel* m_logPanel;

    // Worker threads
    QThread* m_importThread;
    ImportWorker* m_importWorker;
    QThread* m_pipelineThread;
    PipelineWorker* m_pipelineWorker;
};

} // namespace m2c::gui
