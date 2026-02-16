#pragma once

#include <QDialog>
#include <QLabel>
#include "core/quality/DeviationMap.h"

namespace m2c::gui {

class QualityReportDialog : public QDialog {
    Q_OBJECT
public:
    explicit QualityReportDialog(const m2c::QualityReport& report,
                                  QWidget* parent = nullptr);
};

} // namespace m2c::gui
