#include "ExportPanel.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGroupBox>
#include <QLabel>
#include <QFileDialog>

namespace m2c::gui {

ExportPanel::ExportPanel(QWidget* parent)
    : QWidget(parent)
{
    auto* layout = new QVBoxLayout(this);

    auto* group = new QGroupBox("Export STEP");
    auto* groupLayout = new QVBoxLayout(group);

    // STEP version
    auto* versionRow = new QHBoxLayout();
    versionRow->addWidget(new QLabel("STEP Version:"));
    m_versionCombo = new QComboBox();
    m_versionCombo->addItem("AP214 (Recommended)", 1);
    m_versionCombo->addItem("AP203", 0);
    versionRow->addWidget(m_versionCombo);
    groupLayout->addLayout(versionRow);

    // Units
    auto* unitsRow = new QHBoxLayout();
    unitsRow->addWidget(new QLabel("Units:"));
    m_unitsCombo = new QComboBox();
    m_unitsCombo->addItem("Millimeters (MM)");
    m_unitsCombo->addItem("Inches (IN)");
    m_unitsCombo->addItem("Meters (M)");
    unitsRow->addWidget(m_unitsCombo);
    groupLayout->addLayout(unitsRow);

    // Output path
    auto* pathRow = new QHBoxLayout();
    m_pathEdit = new QLineEdit();
    m_pathEdit->setPlaceholderText("Output .step file...");
    m_browseBtn = new QPushButton("Browse...");
    pathRow->addWidget(m_pathEdit, 1);
    pathRow->addWidget(m_browseBtn);
    groupLayout->addLayout(pathRow);

    // Export button
    m_exportBtn = new QPushButton("Export STEP");
    m_exportBtn->setStyleSheet("QPushButton { background: #26a; color: white; padding: 8px; }");
    m_exportBtn->setEnabled(false);
    groupLayout->addWidget(m_exportBtn);

    layout->addWidget(group);
    layout->addStretch();

    connect(m_browseBtn, &QPushButton::clicked, this, &ExportPanel::onBrowse);
    connect(m_exportBtn, &QPushButton::clicked, this, &ExportPanel::onExport);
    connect(m_pathEdit, &QLineEdit::textChanged, [this](const QString& text) {
        m_exportBtn->setEnabled(!text.isEmpty());
    });
}

QString ExportPanel::outputPath() const {
    return m_pathEdit->text();
}

int ExportPanel::stepVersion() const {
    return m_versionCombo->currentData().toInt();
}

QString ExportPanel::units() const {
    switch (m_unitsCombo->currentIndex()) {
        case 0: return "MM";
        case 1: return "IN";
        case 2: return "M";
        default: return "MM";
    }
}

void ExportPanel::onBrowse() {
    QString path = QFileDialog::getSaveFileName(this, "Save STEP File", "",
        "STEP Files (*.step *.stp);;All Files (*.*)");
    if (!path.isEmpty()) {
        if (!path.endsWith(".step", Qt::CaseInsensitive) &&
            !path.endsWith(".stp", Qt::CaseInsensitive)) {
            path += ".step";
        }
        m_pathEdit->setText(path);
    }
}

void ExportPanel::onExport() {
    if (!m_pathEdit->text().isEmpty()) {
        emit exportRequested(m_pathEdit->text());
    }
}

} // namespace m2c::gui
