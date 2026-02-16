#pragma once

#include <QDialog>
#include <QTabWidget>
#include "core/pipeline/PipelineConfig.h"

namespace m2c::gui {

class SettingsDialog : public QDialog {
    Q_OBJECT
public:
    explicit SettingsDialog(m2c::PipelineConfig& config, QWidget* parent = nullptr);

    m2c::PipelineConfig getConfig() const;

private:
    void setupUI();
    QWidget* createPreprocessTab();
    QWidget* createSegmentationTab();
    QWidget* createDetectionTab();
    QWidget* createFittingTab();
    QWidget* createBRepTab();

    m2c::PipelineConfig& m_config;
    QTabWidget* m_tabs;
};

} // namespace m2c::gui
