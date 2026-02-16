#pragma once

#include <QWidget>
#include <QPushButton>
#include <QSpinBox>
#include <QDoubleSpinBox>
#include <QListWidget>

namespace m2c::gui {

class SegmentationPanel : public QWidget {
    Q_OBJECT
public:
    explicit SegmentationPanel(QWidget* parent = nullptr);

    void setRegionCount(int count);
    void selectRegion(int regionId);

signals:
    void mergeRequested(int regionA, int regionB);
    void splitRequested(int regionId);
    void redetectRequested(int regionId);

private:
    QListWidget* m_regionList;
    QPushButton* m_mergeBtn;
    QPushButton* m_splitBtn;
    QPushButton* m_redetectBtn;
    QDoubleSpinBox* m_curvThreshold;
    QDoubleSpinBox* m_angleThreshold;
    QSpinBox* m_minFaces;
};

} // namespace m2c::gui
