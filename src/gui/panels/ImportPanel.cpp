#include "ImportPanel.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFileDialog>
#include <QGroupBox>

namespace m2c::gui {

ImportPanel::ImportPanel(QWidget* parent)
    : QWidget(parent)
{
    auto* layout = new QVBoxLayout(this);

    auto* group = new QGroupBox("Import Mesh");
    auto* groupLayout = new QVBoxLayout(group);

    // File path row
    auto* pathRow = new QHBoxLayout();
    m_pathEdit = new QLineEdit();
    m_pathEdit->setPlaceholderText("Select mesh file...");
    m_browseBtn = new QPushButton("Browse...");
    pathRow->addWidget(m_pathEdit, 1);
    pathRow->addWidget(m_browseBtn);
    groupLayout->addLayout(pathRow);

    // Import button
    m_importBtn = new QPushButton("Import");
    m_importBtn->setEnabled(false);
    groupLayout->addWidget(m_importBtn);

    // Progress bar (indeterminate — hidden until import starts)
    m_progressBar = new QProgressBar();
    m_progressBar->setRange(0, 0);  // Indeterminate pulsing mode
    m_progressBar->setTextVisible(false);
    m_progressBar->setFixedHeight(6);
    m_progressBar->hide();
    groupLayout->addWidget(m_progressBar);

    // Info label
    m_infoLabel = new QLabel("No mesh loaded");
    m_infoLabel->setWordWrap(true);
    m_infoLabel->setStyleSheet("color: #888;");
    groupLayout->addWidget(m_infoLabel);

    layout->addWidget(group);
    layout->addStretch();

    // Connections
    connect(m_browseBtn, &QPushButton::clicked, this, &ImportPanel::onBrowse);
    connect(m_importBtn, &QPushButton::clicked, this, &ImportPanel::onImport);
    connect(m_pathEdit, &QLineEdit::textChanged, [this](const QString& text) {
        m_importBtn->setEnabled(!text.isEmpty());
    });
}

QString ImportPanel::filePath() const {
    return m_pathEdit->text();
}

void ImportPanel::setMeshInfo(int vertices, int faces, const QString& format) {
    m_infoLabel->setText(
        QString("Vertices: %1\nFaces: %2\nFormat: %3")
            .arg(vertices).arg(faces).arg(format));
    m_infoLabel->setStyleSheet("color: #0a0;");
}

void ImportPanel::setImporting(bool importing) {
    if (importing) {
        m_progressBar->show();
        m_importBtn->setEnabled(false);
        m_browseBtn->setEnabled(false);
        m_infoLabel->setText("Importing... (this may take a while for large files)");
        m_infoLabel->setStyleSheet("color: #fa0;");
    } else {
        m_progressBar->hide();
        m_browseBtn->setEnabled(true);
        m_importBtn->setEnabled(!m_pathEdit->text().isEmpty());
    }
}

void ImportPanel::onBrowse() {
    QString filter = "Mesh Files (*.stl *.obj *.ply *.fbx *.gltf *.glb "
                     "*.3mf *.amf *.wrl *.x3d *.off *.3ds *.dae);;"
                     "STL Files (*.stl);;OBJ Files (*.obj);;PLY Files (*.ply);;"
                     "FBX Files (*.fbx);;glTF Files (*.gltf *.glb);;"
                     "All Files (*.*)";

    QString path = QFileDialog::getOpenFileName(this, "Open Mesh File", "", filter);
    if (!path.isEmpty()) {
        m_pathEdit->setText(path);
    }
}

void ImportPanel::onImport() {
    QString path = m_pathEdit->text();
    if (!path.isEmpty()) {
        emit importRequested(path);
    }
}

} // namespace m2c::gui
