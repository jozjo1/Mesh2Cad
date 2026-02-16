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

    // Left: Mesh view
    auto* meshContainer = new QWidget();
    auto* meshLayout = new QVBoxLayout(meshContainer);
    meshLayout->setContentsMargins(0, 0, 0, 0);
    auto* meshLabel = new QLabel("Mesh View");
    meshLabel->setAlignment(Qt::AlignCenter);
    meshLabel->setStyleSheet("background: #333; color: #aaa; padding: 2px;");
    m_meshView = new OcctViewWidget();
    meshLayout->addWidget(meshLabel);
    meshLayout->addWidget(m_meshView, 1);

    // Right: CAD view
    auto* cadContainer = new QWidget();
    auto* cadLayout = new QVBoxLayout(cadContainer);
    cadLayout->setContentsMargins(0, 0, 0, 0);
    auto* cadLabel = new QLabel("CAD View");
    cadLabel->setAlignment(Qt::AlignCenter);
    cadLabel->setStyleSheet("background: #333; color: #aaa; padding: 2px;");
    m_cadView = new OcctViewWidget();
    cadLayout->addWidget(cadLabel);
    cadLayout->addWidget(m_cadView, 1);

    m_splitter->addWidget(meshContainer);
    m_splitter->addWidget(cadContainer);
    m_splitter->setStretchFactor(0, 1);
    m_splitter->setStretchFactor(1, 1);

    layout->addWidget(m_splitter);
}

void DualViewWidget::fitAllViews() {
    m_meshView->fitAll();
    m_cadView->fitAll();
}

void DualViewWidget::syncViews() {
    m_cadView->syncCameraFrom(m_meshView);
}

} // namespace m2c::gui
