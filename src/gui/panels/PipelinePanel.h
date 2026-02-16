#pragma once

#include <QWidget>
#include <QPushButton>
#include <QProgressBar>
#include <QListWidget>
#include <QLabel>
#include "core/common/Types.h"

namespace m2c::gui {

class PipelinePanel : public QWidget {
    Q_OBJECT
public:
    explicit PipelinePanel(QWidget* parent = nullptr);

    void setStageStatus(m2c::PipelineStageId stage, const QString& status);
    void setStageProgress(m2c::PipelineStageId stage, float fraction);
    void setRunning(bool running);

signals:
    void runRequested();
    void cancelRequested();
    void runStageRequested(m2c::PipelineStageId stage);

private:
    QListWidget* m_stageList;
    QPushButton* m_runAllBtn;
    QPushButton* m_cancelBtn;
    QProgressBar* m_progressBar;
    QLabel* m_statusLabel;
};

} // namespace m2c::gui
