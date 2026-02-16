#include "QualityReportDialog.h"
#include <QVBoxLayout>
#include <QFormLayout>
#include <QGroupBox>
#include <QDialogButtonBox>

namespace m2c::gui {

QualityReportDialog::QualityReportDialog(const m2c::QualityReport& report,
                                           QWidget* parent)
    : QDialog(parent)
{
    setWindowTitle("Quality Report");
    setMinimumWidth(400);

    auto* layout = new QVBoxLayout(this);

    // Deviation group
    auto* devGroup = new QGroupBox("Geometric Deviation");
    auto* devForm = new QFormLayout(devGroup);
    devForm->addRow("Max Deviation:", new QLabel(QString::number(report.maxDeviation, 'f', 4) + " mm"));
    devForm->addRow("Mean Deviation:", new QLabel(QString::number(report.meanDeviation, 'f', 4) + " mm"));
    devForm->addRow("RMS Deviation:", new QLabel(QString::number(report.rmsDeviation, 'f', 4) + " mm"));
    devForm->addRow("Within Tolerance:", new QLabel(QString::number(report.percentWithinBand, 'f', 1) + "%"));
    layout->addWidget(devGroup);

    // Topology group
    auto* topoGroup = new QGroupBox("Topology");
    auto* topoForm = new QFormLayout(topoGroup);
    topoForm->addRow("Valid Solid:", new QLabel(report.isValidSolid ? "Yes" : "No"));
    topoForm->addRow("Closed:", new QLabel(report.isClosed ? "Yes" : "No"));
    topoForm->addRow("Faces:", new QLabel(QString::number(report.faceCount)));
    topoForm->addRow("Edges:", new QLabel(QString::number(report.edgeCount)));
    layout->addWidget(topoGroup);

    // Volume group
    auto* volGroup = new QGroupBox("Volume / Area Comparison");
    auto* volForm = new QFormLayout(volGroup);
    volForm->addRow("Mesh Volume:", new QLabel(QString::number(report.meshVolume, 'f', 2)));
    volForm->addRow("B-Rep Volume:", new QLabel(QString::number(report.brepVolume, 'f', 2)));
    volForm->addRow("Volume Diff:", new QLabel(QString::number(report.volumeDiffPercent, 'f', 1) + "%"));
    volForm->addRow("Mesh Area:", new QLabel(QString::number(report.meshArea, 'f', 2)));
    volForm->addRow("B-Rep Area:", new QLabel(QString::number(report.brepArea, 'f', 2)));
    volForm->addRow("Area Diff:", new QLabel(QString::number(report.areaDiffPercent, 'f', 1) + "%"));
    layout->addWidget(volGroup);

    // OK button
    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok);
    connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
    layout->addWidget(buttons);
}

} // namespace m2c::gui
