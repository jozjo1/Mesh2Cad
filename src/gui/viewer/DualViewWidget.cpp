#include "DualViewWidget.h"
#include <QHBoxLayout>
#include <QLabel>

namespace m2c::gui {

DualViewWidget::DualViewWidget(QWidget* parent)
    : QWidget(parent)
{
    auto* layout = new QHBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);

    m_splitter = new QSplitter(Qt::Horizontal, this);

    // Left: Mesh view placeholder (OCCT viewer created on demand)
    auto* meshContainer = new QWidget();
    auto* meshLayout = new QVBoxLayout(meshContainer);
    meshLayout->setContentsMargins(0, 0, 0, 0);
    auto* meshLabel = new QLabel("Mesh View");
    meshLabel->setAlignment(Qt::AlignCenter);
    meshLabel->setStyleSheet("background: #333; color: #aaa; padding: 2px;");

    m_meshView = nullptr;  // Created on demand
    auto* meshPlaceholder = new QLabel("3D Mesh Viewer\n\nImport a mesh file to begin.");
    meshPlaceholder->setAlignment(Qt::AlignCenter);
    meshPlaceholder->setStyleSheet("background: #2b2b2b; color: #888; font-size: 14px;");
    meshPlaceholder->setMinimumSize(200, 200);
    meshLayout->addWidget(meshLabel);
    meshLayout->addWidget(meshPlaceholder, 1);

    // Right: CAD view placeholder
    auto* cadContainer = new QWidget();
    auto* cadLayout = new QVBoxLayout(cadContainer);
    cadLayout->setContentsMargins(0, 0, 0, 0);
    auto* cadLabel = new QLabel("CAD View");
    cadLabel->setAlignment(Qt::AlignCenter);
    cadLabel->setStyleSheet("background: #333; color: #aaa; padding: 2px;");

    m_cadView = nullptr;  // Created on demand
    auto* cadPlaceholder = new QLabel("3D CAD Viewer\n\nRun the pipeline to generate CAD.");
    cadPlaceholder->setAlignment(Qt::AlignCenter);
    cadPlaceholder->setStyleSheet("background: #2b2b2b; color: #888; font-size: 14px;");
    cadPlaceholder->setMinimumSize(200, 200);
    cadLayout->addWidget(cadLabel);
    cadLayout->addWidget(cadPlaceholder, 1);

    m_splitter->addWidget(meshContainer);
    m_splitter->addWidget(cadContainer);
    m_splitter->setStretchFactor(0, 1);
    m_splitter->setStretchFactor(1, 1);

    layout->addWidget(m_splitter);
}

void DualViewWidget::fitAllViews() {
    if (m_meshView) m_meshView->fitAll();
    if (m_cadView) m_cadView->fitAll();
}

void DualViewWidget::syncViews() {
    if (m_cadView && m_meshView) m_cadView->syncCameraFrom(m_meshView);
}

} // namespace m2c::gui
