#include "PropertiesPanel.h"
#include <QVBoxLayout>
#include <QGroupBox>

namespace m2c::gui {

PropertiesPanel::PropertiesPanel(QWidget* parent)
    : QWidget(parent)
{
    auto* layout = new QVBoxLayout(this);

    auto* group = new QGroupBox("Properties");
    auto* formLayout = new QFormLayout(group);

    m_regionIdLabel = new QLabel("-");
    m_typeLabel = new QLabel("-");
    m_areaLabel = new QLabel("-");
    m_curvatureLabel = new QLabel("-");
    m_fitErrorLabel = new QLabel("-");

    formLayout->addRow("Region:", m_regionIdLabel);
    formLayout->addRow("Type:", m_typeLabel);
    formLayout->addRow("Area:", m_areaLabel);
    formLayout->addRow("Curvature:", m_curvatureLabel);
    formLayout->addRow("Fit Error:", m_fitErrorLabel);

    layout->addWidget(group);
    layout->addStretch();
}

void PropertiesPanel::setRegionInfo(int regionId, m2c::SurfaceType type,
                                      float area, float curvature, float fitError) {
    m_regionIdLabel->setText(QString::number(regionId));
    m_typeLabel->setText(m2c::surfaceTypeName(type));
    m_areaLabel->setText(QString::number(area, 'f', 2) + " mm2");
    m_curvatureLabel->setText(QString::number(curvature, 'f', 4));
    m_fitErrorLabel->setText(QString::number(fitError, 'f', 4) + " mm");
}

void PropertiesPanel::clearInfo() {
    m_regionIdLabel->setText("-");
    m_typeLabel->setText("-");
    m_areaLabel->setText("-");
    m_curvatureLabel->setText("-");
    m_fitErrorLabel->setText("-");
}

} // namespace m2c::gui
