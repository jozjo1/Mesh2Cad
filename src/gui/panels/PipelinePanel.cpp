#include "PipelinePanel.h"
#include <QVBoxLayout>
#include <QGroupBox>

namespace m2c::gui {

PipelinePanel::PipelinePanel(QWidget* parent)
    : QWidget(parent)
{
    auto* layout = new QVBoxLayout(this);

    auto* group = new QGroupBox("Pipeline");
    auto* groupLayout = new QVBoxLayout(group);

    // Stage list
    m_stageList = new QListWidget();
    const char* stageNames[] = {
        "1. Import", "2. Preprocess", "3. Analyze", "4. Segment",
        "5. Detect", "6. Fit", "7. Build B-Rep", "8. Heal",
        "9. Validate", "10. Export"
    };
    for (const auto& name : stageNames) {
        auto* item = new QListWidgetItem(name);
        item->setForeground(QColor("#888"));
        m_stageList->addItem(item);
    }
    groupLayout->addWidget(m_stageList);

    // Progress bar
    m_progressBar = new QProgressBar();
    m_progressBar->setRange(0, 100);
    m_progressBar->setValue(0);
    groupLayout->addWidget(m_progressBar);

    // Status label
    m_statusLabel = new QLabel("Ready");
    m_statusLabel->setStyleSheet("color: #888;");
    groupLayout->addWidget(m_statusLabel);

    // Buttons
    auto* btnLayout = new QHBoxLayout();
    m_runAllBtn = new QPushButton("Run All");
    m_runAllBtn->setStyleSheet("QPushButton { background: #2a6; color: white; padding: 8px; }");
    m_cancelBtn = new QPushButton("Cancel");
    m_cancelBtn->setEnabled(false);
    m_cancelBtn->setStyleSheet("QPushButton { background: #a33; color: white; padding: 8px; }");
    btnLayout->addWidget(m_runAllBtn);
    btnLayout->addWidget(m_cancelBtn);
    groupLayout->addLayout(btnLayout);

    layout->addWidget(group);
    layout->addStretch();

    // Connections
    connect(m_runAllBtn, &QPushButton::clicked, this, &PipelinePanel::runRequested);
    connect(m_cancelBtn, &QPushButton::clicked, this, &PipelinePanel::cancelRequested);
    connect(m_stageList, &QListWidget::itemDoubleClicked, [this](QListWidgetItem* item) {
        int row = m_stageList->row(item);
        emit runStageRequested(static_cast<m2c::PipelineStageId>(row));
    });
}

void PipelinePanel::setStageStatus(m2c::PipelineStageId stage, const QString& status) {
    int idx = static_cast<int>(stage);
    if (idx >= 0 && idx < m_stageList->count()) {
        auto* item = m_stageList->item(idx);
        QString baseName = item->text().split(" - ").first();
        item->setText(baseName + " - " + status);

        if (status == "Running") {
            item->setForeground(QColor("#fa0"));
        } else if (status == "Done") {
            item->setForeground(QColor("#0a0"));
        } else if (status == "Failed") {
            item->setForeground(QColor("#f00"));
        }
    }
}

void PipelinePanel::setStageProgress(m2c::PipelineStageId stage, float fraction) {
    m_progressBar->setValue(static_cast<int>(fraction * 100));
}

void PipelinePanel::setRunning(bool running) {
    m_runAllBtn->setEnabled(!running);
    m_cancelBtn->setEnabled(running);
    m_statusLabel->setText(running ? "Processing..." : "Ready");
}

} // namespace m2c::gui
