#include "SettingsDialog.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QDoubleSpinBox>
#include <QSpinBox>
#include <QCheckBox>
#include <QLabel>

namespace m2c::gui {

SettingsDialog::SettingsDialog(m2c::PipelineConfig& config, QWidget* parent)
    : QDialog(parent)
    , m_config(config)
{
    setWindowTitle("Pipeline Settings");
    setMinimumSize(500, 400);
    setupUI();
}

void SettingsDialog::setupUI() {
    auto* layout = new QVBoxLayout(this);

    m_tabs = new QTabWidget();
    m_tabs->addTab(createPreprocessTab(), "Preprocess");
    m_tabs->addTab(createSegmentationTab(), "Segmentation");
    m_tabs->addTab(createDetectionTab(), "Detection");
    m_tabs->addTab(createFittingTab(), "Fitting");
    m_tabs->addTab(createBRepTab(), "B-Rep");
    layout->addWidget(m_tabs);

    auto* buttons = new QDialogButtonBox(
        QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    layout->addWidget(buttons);
}

QWidget* SettingsDialog::createPreprocessTab() {
    auto* w = new QWidget();
    auto* form = new QFormLayout(w);

    auto* smoothCheck = new QCheckBox("Enable smoothing");
    smoothCheck->setChecked(m_config.preprocess.smooth);
    form->addRow(smoothCheck);

    auto* smoothIter = new QSpinBox();
    smoothIter->setRange(1, 100);
    smoothIter->setValue(m_config.preprocess.smoothIterations);
    form->addRow("Smooth iterations:", smoothIter);

    auto* decimateCheck = new QCheckBox("Enable decimation");
    decimateCheck->setChecked(m_config.preprocess.decimate);
    form->addRow(decimateCheck);

    auto* decimateRatio = new QDoubleSpinBox();
    decimateRatio->setRange(0.01, 1.0);
    decimateRatio->setValue(m_config.preprocess.targetFaceRatio);
    decimateRatio->setSingleStep(0.05);
    form->addRow("Target face ratio:", decimateRatio);

    return w;
}

QWidget* SettingsDialog::createSegmentationTab() {
    auto* w = new QWidget();
    auto* form = new QFormLayout(w);

    auto* curvThresh = new QDoubleSpinBox();
    curvThresh->setRange(0.001, 10.0);
    curvThresh->setValue(m_config.segmentation.maxCurvatureDiff);
    curvThresh->setDecimals(3);
    form->addRow("Curvature threshold:", curvThresh);

    auto* angleThresh = new QDoubleSpinBox();
    angleThresh->setRange(1.0, 90.0);
    angleThresh->setValue(m_config.segmentation.maxDihedralAngleDeg);
    angleThresh->setSuffix(" deg");
    form->addRow("Dihedral angle threshold:", angleThresh);

    auto* minFaces = new QSpinBox();
    minFaces->setRange(1, 100000);
    minFaces->setValue(m_config.segmentation.minRegionFaces);
    form->addRow("Min region faces:", minFaces);

    return w;
}

QWidget* SettingsDialog::createDetectionTab() {
    auto* w = new QWidget();
    auto* form = new QFormLayout(w);

    auto* distThresh = new QDoubleSpinBox();
    distThresh->setRange(0.001, 100.0);
    distThresh->setValue(m_config.detection.ransacDistanceThreshold);
    distThresh->setDecimals(3);
    form->addRow("RANSAC distance threshold:", distThresh);

    auto* maxIter = new QSpinBox();
    maxIter->setRange(100, 1000000);
    maxIter->setValue(m_config.detection.ransacMaxIterations);
    maxIter->setSingleStep(1000);
    form->addRow("RANSAC max iterations:", maxIter);

    auto* inlierRatio = new QDoubleSpinBox();
    inlierRatio->setRange(0.1, 1.0);
    inlierRatio->setValue(m_config.detection.minInlierRatio);
    inlierRatio->setSingleStep(0.05);
    form->addRow("Min inlier ratio:", inlierRatio);

    auto* planes = new QCheckBox("Detect planes");
    planes->setChecked(m_config.detection.detectPlanes);
    form->addRow(planes);

    auto* cylinders = new QCheckBox("Detect cylinders");
    cylinders->setChecked(m_config.detection.detectCylinders);
    form->addRow(cylinders);

    auto* spheres = new QCheckBox("Detect spheres");
    spheres->setChecked(m_config.detection.detectSpheres);
    form->addRow(spheres);

    auto* cones = new QCheckBox("Detect cones");
    cones->setChecked(m_config.detection.detectCones);
    form->addRow(cones);

    auto* tori = new QCheckBox("Detect tori");
    tori->setChecked(m_config.detection.detectTori);
    form->addRow(tori);

    return w;
}

QWidget* SettingsDialog::createFittingTab() {
    auto* w = new QWidget();
    auto* form = new QFormLayout(w);

    auto* nurbsDegree = new QSpinBox();
    nurbsDegree->setRange(2, 10);
    nurbsDegree->setValue(m_config.fitting.nurbsMaxDegree);
    form->addRow("NURBS max degree:", nurbsDegree);

    auto* nurbsSegments = new QSpinBox();
    nurbsSegments->setRange(1, 100);
    nurbsSegments->setValue(m_config.fitting.nurbsMaxSegments);
    form->addRow("NURBS max segments:", nurbsSegments);

    auto* nurbsTol = new QDoubleSpinBox();
    nurbsTol->setRange(0.001, 10.0);
    nurbsTol->setValue(m_config.fitting.nurbsTolerance);
    nurbsTol->setDecimals(3);
    form->addRow("NURBS tolerance:", nurbsTol);

    return w;
}

QWidget* SettingsDialog::createBRepTab() {
    auto* w = new QWidget();
    auto* form = new QFormLayout(w);

    auto* sewTol = new QDoubleSpinBox();
    sewTol->setRange(0.0001, 10.0);
    sewTol->setValue(m_config.brep.sewingTolerance);
    sewTol->setDecimals(4);
    form->addRow("Sewing tolerance:", sewTol);

    auto* solidify = new QCheckBox("Attempt solidification");
    solidify->setChecked(m_config.brep.attemptSolidification);
    form->addRow(solidify);

    return w;
}

m2c::PipelineConfig SettingsDialog::getConfig() const {
    return m_config;
}

} // namespace m2c::gui
