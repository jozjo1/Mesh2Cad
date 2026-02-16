#include "MainWindow.h"

#include <QMenuBar>
#include <QToolBar>
#include <QDockWidget>
#include <QStatusBar>
#include <QMessageBox>
#include <QFileDialog>
#include <QFileInfo>
#include <QApplication>

#include "core/common/Logger.h"

namespace m2c::gui {

MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent)
{
    setWindowTitle("Mesh2Cad - Mesh to CAD Converter");
    resize(1400, 900);

    setupUI();
    setupMenuBar();
    setupToolBar();
    setupDockWidgets();
    setupWorkerThreads();
    setupConnections();

    // Setup logger callback for GUI log panel
    m2c::Logger::setCallback([this](spdlog::level::level_enum level, const std::string& msg) {
        QString qlevel;
        switch (level) {
            case spdlog::level::err:   qlevel = "ERROR"; break;
            case spdlog::level::warn:  qlevel = "WARN"; break;
            case spdlog::level::info:  qlevel = "INFO"; break;
            case spdlog::level::debug: qlevel = "DEBUG"; break;
            default: qlevel = "TRACE"; break;
        }
        QMetaObject::invokeMethod(this, [this, msg, qlevel]() {
            m_logPanel->appendLog(QString::fromStdString(msg), qlevel);
        }, Qt::QueuedConnection);
    });

    statusBar()->showMessage("Ready");
    logMessage("Mesh2Cad initialized. Import a mesh file to begin.", "INFO");
}

MainWindow::~MainWindow() {
    // Stop worker threads
    if (m_importThread) {
        m_importThread->quit();
        m_importThread->wait();
    }
    if (m_pipelineThread) {
        m_pipeline.cancel();
        m_pipelineThread->quit();
        m_pipelineThread->wait();
    }
}

void MainWindow::setupUI() {
    // Central widget: dual 3D viewport
    m_dualView = new DualViewWidget(this);
    setCentralWidget(m_dualView);
}

void MainWindow::setupMenuBar() {
    // File menu
    auto* fileMenu = menuBar()->addMenu("&File");
    fileMenu->addAction("&Open Mesh...", this, [this]() {
        QString path = QFileDialog::getOpenFileName(this, "Open Mesh File", "",
            "Mesh Files (*.stl *.obj *.ply *.fbx *.gltf *.glb *.3mf *.amf *.wrl *.x3d *.off);;"
            "All Files (*.*)");
        if (!path.isEmpty()) {
            onImportRequested(path);
        }
    }, QKeySequence::Open);

    fileMenu->addAction("&Export STEP...", this, [this]() {
        QString path = QFileDialog::getSaveFileName(this, "Export STEP", "",
            "STEP Files (*.step *.stp)");
        if (!path.isEmpty()) {
            onExportRequested(path);
        }
    }, QKeySequence("Ctrl+E"));

    fileMenu->addSeparator();
    fileMenu->addAction("E&xit", qApp, &QApplication::quit, QKeySequence::Quit);

    // View menu
    auto* viewMenu = menuBar()->addMenu("&View");
    viewMenu->addAction("Fit &All", this, [this]() {
        m_dualView->fitAllViews();
    }, QKeySequence("Ctrl+F"));
    viewMenu->addAction("&Sync Views", this, [this]() {
        m_dualView->syncViews();
    });

    viewMenu->addSeparator();
    viewMenu->addAction("Front", this, [this]() {
        if (m_dualView->meshView()) m_dualView->meshView()->setViewDirection(V3d_Yneg);
        if (m_dualView->cadView()) m_dualView->cadView()->setViewDirection(V3d_Yneg);
    });
    viewMenu->addAction("Back", this, [this]() {
        if (m_dualView->meshView()) m_dualView->meshView()->setViewDirection(V3d_Ypos);
        if (m_dualView->cadView()) m_dualView->cadView()->setViewDirection(V3d_Ypos);
    });
    viewMenu->addAction("Top", this, [this]() {
        if (m_dualView->meshView()) m_dualView->meshView()->setViewDirection(V3d_Zpos);
        if (m_dualView->cadView()) m_dualView->cadView()->setViewDirection(V3d_Zpos);
    });
    viewMenu->addAction("Isometric", this, [this]() {
        if (m_dualView->meshView()) m_dualView->meshView()->setViewDirection(V3d_XposYnegZpos);
        if (m_dualView->cadView()) m_dualView->cadView()->setViewDirection(V3d_XposYnegZpos);
    });

    // Processing menu
    auto* procMenu = menuBar()->addMenu("&Processing");
    procMenu->addAction("&Run Pipeline", this, &MainWindow::onRunPipeline, QKeySequence("Ctrl+R"));
    procMenu->addAction("&Cancel", this, &MainWindow::onCancelPipeline, QKeySequence("Ctrl+."));

    // Help menu
    auto* helpMenu = menuBar()->addMenu("&Help");
    helpMenu->addAction("&About", this, [this]() {
        QMessageBox::about(this, "About Mesh2Cad",
            "Mesh2Cad v0.1.0\n\n"
            "Convert 3D mesh scans to parametric CAD STEP files.\n\n"
            "Supports: STL, OBJ, PLY, FBX, glTF, 3MF, AMF, WRL, X3D, OFF\n"
            "Output: STEP (AP203/AP214)");
    });
}

void MainWindow::setupToolBar() {
    auto* toolbar = addToolBar("Main");
    toolbar->setMovable(false);

    toolbar->addAction("Open", this, [this]() {
        QString path = QFileDialog::getOpenFileName(this, "Open Mesh File", "",
            "Mesh Files (*.stl *.obj *.ply *.fbx *.gltf *.glb *.3mf *.amf *.wrl *.x3d *.off)");
        if (!path.isEmpty()) onImportRequested(path);
    });

    toolbar->addAction("Run", this, &MainWindow::onRunPipeline);
    toolbar->addAction("Stop", this, &MainWindow::onCancelPipeline);
    toolbar->addSeparator();
    toolbar->addAction("Fit All", this, [this]() { m_dualView->fitAllViews(); });
}

void MainWindow::setupDockWidgets() {
    // Left side: Import, Pipeline, Properties
    auto* importDock = new QDockWidget("Import", this);
    m_importPanel = new ImportPanel();
    importDock->setWidget(m_importPanel);
    addDockWidget(Qt::LeftDockWidgetArea, importDock);

    auto* pipelineDock = new QDockWidget("Pipeline", this);
    m_pipelinePanel = new PipelinePanel();
    pipelineDock->setWidget(m_pipelinePanel);
    addDockWidget(Qt::LeftDockWidgetArea, pipelineDock);

    auto* segDock = new QDockWidget("Segmentation", this);
    m_segPanel = new SegmentationPanel();
    segDock->setWidget(m_segPanel);
    addDockWidget(Qt::LeftDockWidgetArea, segDock);

    auto* propsDock = new QDockWidget("Properties", this);
    m_propsPanel = new PropertiesPanel();
    propsDock->setWidget(m_propsPanel);
    addDockWidget(Qt::LeftDockWidgetArea, propsDock);

    // Tabify left docks
    tabifyDockWidget(pipelineDock, segDock);
    pipelineDock->raise();

    // Right side: Export
    auto* exportDock = new QDockWidget("Export", this);
    m_exportPanel = new ExportPanel();
    exportDock->setWidget(m_exportPanel);
    addDockWidget(Qt::RightDockWidgetArea, exportDock);

    // Bottom: Log
    auto* logDock = new QDockWidget("Log", this);
    m_logPanel = new LogPanel();
    logDock->setWidget(m_logPanel);
    addDockWidget(Qt::BottomDockWidgetArea, logDock);
}

void MainWindow::setupWorkerThreads() {
    // Import worker thread
    m_importThread = new QThread(this);
    m_importWorker = new ImportWorker();
    m_importWorker->moveToThread(m_importThread);
    connect(m_importThread, &QThread::finished, m_importWorker, &QObject::deleteLater);
    m_importThread->start();

    // Pipeline worker thread
    m_pipelineThread = new QThread(this);
    m_pipelineWorker = new PipelineWorker(&m_pipeline);
    m_pipelineWorker->moveToThread(m_pipelineThread);
    connect(m_pipelineThread, &QThread::finished, m_pipelineWorker, &QObject::deleteLater);
    m_pipelineThread->start();
}

void MainWindow::setupConnections() {
    // Import panel -> Import worker
    connect(m_importPanel, &ImportPanel::importRequested,
            this, &MainWindow::onImportRequested);

    // Import worker results
    connect(m_importWorker, &ImportWorker::importFinished,
            this, &MainWindow::onImportFinished);
    connect(m_importWorker, &ImportWorker::importFailed,
            this, &MainWindow::onImportFailed);

    // Pipeline panel -> Pipeline worker
    connect(m_pipelinePanel, &PipelinePanel::runRequested,
            this, &MainWindow::onRunPipeline);
    connect(m_pipelinePanel, &PipelinePanel::cancelRequested,
            this, &MainWindow::onCancelPipeline);

    // Pipeline worker -> UI
    connect(m_pipelineWorker, &PipelineWorker::stageStarted,
            this, &MainWindow::onStageStarted);
    connect(m_pipelineWorker, &PipelineWorker::stageCompleted,
            this, &MainWindow::onStageCompleted);
    connect(m_pipelineWorker, &PipelineWorker::progressUpdated,
            this, &MainWindow::onProgressUpdated);
    connect(m_pipelineWorker, &PipelineWorker::pipelineFinished,
            this, &MainWindow::onPipelineFinished);

    // Export panel
    connect(m_exportPanel, &ExportPanel::exportRequested,
            this, &MainWindow::onExportRequested);
}

void MainWindow::onImportRequested(const QString& filePath) {
    logMessage("Importing: " + filePath);

    // Show file size so user knows why large files take a while
    QFileInfo fi(filePath);
    double sizeMB = fi.size() / (1024.0 * 1024.0);
    QString sizeStr = sizeMB >= 1.0 ? QString::number(sizeMB, 'f', 1) + " MB"
                                    : QString::number(fi.size() / 1024.0, 'f', 0) + " KB";
    statusBar()->showMessage(QString("Importing %1 (%2)...").arg(fi.fileName()).arg(sizeStr));

    m_importPanel->setImporting(true);
    QMetaObject::invokeMethod(m_importWorker, "importFile",
                               Qt::QueuedConnection,
                               Q_ARG(QString, filePath));
}

void MainWindow::onImportFinished(std::shared_ptr<m2c::MeshData> mesh) {
    m_importPanel->setImporting(false);

    m_pipeline.context().mesh = mesh;
    m_pipeline.context().config.inputPath = mesh->sourcePath;

    m_importPanel->setMeshInfo(
        static_cast<int>(mesh->vertexCount()),
        static_cast<int>(mesh->faceCount()),
        QString::fromStdString(mesh->sourceFormat));

    // Display mesh in viewer (if viewer is available)
    if (m_dualView->meshView()) {
        m_dualView->meshView()->clearAll();
        m_dualView->meshView()->displayMesh(*mesh);
    }

    logMessage(QString("Imported: %1 vertices, %2 faces")
        .arg(mesh->vertexCount()).arg(mesh->faceCount()));
    statusBar()->showMessage("Mesh imported successfully");
}

void MainWindow::onImportFailed(const QString& error) {
    m_importPanel->setImporting(false);
    logMessage("Import failed: " + error, "ERROR");
    statusBar()->showMessage("Import failed");
    QMessageBox::critical(this, "Import Error", error);
}

void MainWindow::onRunPipeline() {
    auto& ctx = m_pipeline.context();
    if (!ctx.mesh) {
        QMessageBox::warning(this, "No Mesh", "Please import a mesh file first.");
        return;
    }

    // Set export path if specified
    QString exportPath = m_exportPanel->outputPath();
    if (!exportPath.isEmpty()) {
        ctx.config.exportCfg.outputPath = exportPath.toStdString();
        ctx.config.exportCfg.stepVersion =
            m_exportPanel->stepVersion() == 0 ?
                m2c::ExportConfig::AP203 : m2c::ExportConfig::AP214;
        ctx.config.exportCfg.units = m_exportPanel->units().toStdString();
    }

    m_pipelinePanel->setRunning(true);
    logMessage("Starting pipeline...");

    // Determine starting stage (skip import since we already have the mesh)
    QMetaObject::invokeMethod(m_pipelineWorker, "runRange",
                               Qt::QueuedConnection,
                               Q_ARG(m2c::PipelineStageId, m2c::PipelineStageId::Preprocess),
                               Q_ARG(m2c::PipelineStageId,
                                     exportPath.isEmpty() ?
                                         m2c::PipelineStageId::Validate :
                                         m2c::PipelineStageId::Export));
}

void MainWindow::onCancelPipeline() {
    logMessage("Cancelling pipeline...", "WARN");
    QMetaObject::invokeMethod(m_pipelineWorker, "cancel", Qt::QueuedConnection);
}

void MainWindow::onStageStarted(m2c::PipelineStageId stage) {
    m_pipelinePanel->setStageStatus(stage, "Running");
    statusBar()->showMessage(QString("Running: %1").arg(m2c::stageName(stage)));
}

void MainWindow::onStageCompleted(m2c::PipelineStageId stage, bool success, const QString& error) {
    if (success) {
        m_pipelinePanel->setStageStatus(stage, "Done");
        updateViewsAfterStage(stage);
    } else {
        m_pipelinePanel->setStageStatus(stage, "Failed");
        if (!error.isEmpty()) {
            logMessage(QString("Stage %1 failed: %2").arg(m2c::stageName(stage)).arg(error), "ERROR");
        }
    }
}

void MainWindow::onProgressUpdated(m2c::PipelineStageId stage, float fraction, const QString& message) {
    m_pipelinePanel->setStageProgress(stage, fraction);
    if (!message.isEmpty()) {
        statusBar()->showMessage(message);
    }
}

void MainWindow::onPipelineFinished(bool success) {
    m_pipelinePanel->setRunning(false);
    if (success) {
        logMessage("Pipeline completed successfully!");
        statusBar()->showMessage("Pipeline complete");
    } else {
        logMessage("Pipeline finished with errors", "WARN");
        statusBar()->showMessage("Pipeline finished with errors");
    }
}

void MainWindow::onExportRequested(const QString& outputPath) {
    auto& ctx = m_pipeline.context();
    if (ctx.solidShape.IsNull()) {
        QMessageBox::warning(this, "No CAD Result",
            "Run the pipeline first to generate a CAD model.");
        return;
    }

    ctx.config.exportCfg.outputPath = outputPath.toStdString();
    ctx.config.exportCfg.stepVersion =
        m_exportPanel->stepVersion() == 0 ?
            m2c::ExportConfig::AP203 : m2c::ExportConfig::AP214;
    ctx.config.exportCfg.units = m_exportPanel->units().toStdString();

    QMetaObject::invokeMethod(m_pipelineWorker, "runStage",
                               Qt::QueuedConnection,
                               Q_ARG(m2c::PipelineStageId, m2c::PipelineStageId::Export));
}

void MainWindow::updateViewsAfterStage(m2c::PipelineStageId stage) {
    auto& ctx = m_pipeline.context();

    switch (stage) {
        case m2c::PipelineStageId::Segment:
            // Update mesh view with segmentation colors
            if (ctx.mesh && ctx.segmentation) {
                if (m_dualView->meshView()) {
                    m_dualView->meshView()->clearAll();
                    m_dualView->meshView()->displayMesh(*ctx.mesh, ctx.segmentation.get());
                }
                m_segPanel->setRegionCount(ctx.segmentation->regionCount());
            }
            break;

        case m2c::PipelineStageId::Heal:
        case m2c::PipelineStageId::BuildBRep:
            // Display CAD result
            if (!ctx.solidShape.IsNull()) {
                if (m_dualView->cadView()) {
                    m_dualView->cadView()->clearAll();
                    m_dualView->cadView()->displayShape(ctx.solidShape);
                }
                m_dualView->syncViews();
            }
            break;

        case m2c::PipelineStageId::Export:
            logMessage("STEP file exported: " +
                QString::fromStdString(ctx.config.exportCfg.outputPath));
            break;

        default:
            break;
    }
}

void MainWindow::logMessage(const QString& message, const QString& level) {
    m_logPanel->appendLog(message, level);
}

} // namespace m2c::gui
