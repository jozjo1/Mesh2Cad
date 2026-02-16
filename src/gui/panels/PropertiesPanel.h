#pragma once

#include <QWidget>
#include <QLabel>
#include <QFormLayout>
#include "core/common/Types.h"

namespace m2c::gui {

class PropertiesPanel : public QWidget {
    Q_OBJECT
public:
    explicit PropertiesPanel(QWidget* parent = nullptr);

    void setRegionInfo(int regionId, m2c::SurfaceType type,
                       float area, float curvature, float fitError);
    void clearInfo();

private:
    QLabel* m_regionIdLabel;
    QLabel* m_typeLabel;
    QLabel* m_areaLabel;
    QLabel* m_curvatureLabel;
    QLabel* m_fitErrorLabel;
};

} // namespace m2c::gui
