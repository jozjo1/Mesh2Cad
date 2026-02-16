#include "SegmentationPanel.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGroupBox>
#include <QLabel>
#include <QFormLayout>

namespace m2c::gui {

SegmentationPanel::SegmentationPanel(QWidget* parent)
    : QWidget(parent)
{
    auto* layout = new QVBoxLayout(this);

    // Parameters
    auto* paramGroup = new QGroupBox("Segmentation Parameters");
    auto* paramLayout = new QFormLayout(paramGroup);

    m_curvThreshold = new QDoubleSpinBox();
    m_curvThreshold->setRange(0.001, 10.0);
    m_curvThreshold->setValue(0.1);
    m_curvThreshold->setSingleStep(0.01);
    paramLayout->addRow("Curvature Threshold:", m_curvThreshold);

    m_angleThreshold = new QDoubleSpinBox();
    m_angleThreshold->setRange(1.0, 90.0);
    m_angleThreshold->setValue(15.0);
    m_angleThreshold->setSingleStep(1.0);
    m_angleThreshold->setSuffix(" deg");
    paramLayout->addRow("Dihedral Angle:", m_angleThreshold);

    m_minFaces = new QSpinBox();
    m_minFaces->setRange(1, 10000);
    m_minFaces->setValue(10);
    paramLayout->addRow("Min Region Faces:", m_minFaces);

    layout->addWidget(paramGroup);

    // Regions
    auto* regionGroup = new QGroupBox("Regions");
    auto* regionLayout = new QVBoxLayout(regionGroup);

    m_regionList = new QListWidget();
    regionLayout->addWidget(m_regionList);

    auto* btnRow = new QHBoxLayout();
    m_mergeBtn = new QPushButton("Merge");
    m_mergeBtn->setToolTip("Merge selected regions");
    m_splitBtn = new QPushButton("Split");
    m_splitBtn->setToolTip("Split selected region");
    m_redetectBtn = new QPushButton("Re-detect");
    m_redetectBtn->setToolTip("Re-run primitive detection on selected region");
    btnRow->addWidget(m_mergeBtn);
    btnRow->addWidget(m_splitBtn);
    btnRow->addWidget(m_redetectBtn);
    regionLayout->addLayout(btnRow);

    layout->addWidget(regionGroup);
    layout->addStretch();
}

void SegmentationPanel::setRegionCount(int count) {
    m_regionList->clear();
    for (int i = 0; i < count; ++i) {
        m_regionList->addItem(QString("Region %1").arg(i));
    }
}

void SegmentationPanel::selectRegion(int regionId) {
    if (regionId >= 0 && regionId < m_regionList->count()) {
        m_regionList->setCurrentRow(regionId);
    }
}

} // namespace m2c::gui
