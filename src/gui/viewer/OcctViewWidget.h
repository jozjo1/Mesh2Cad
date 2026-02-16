#pragma once

#include <QWidget>
#include <QMouseEvent>
#include <QWheelEvent>

#include <AIS_InteractiveContext.hxx>
#include <AIS_ViewController.hxx>
#include <V3d_View.hxx>
#include <V3d_Viewer.hxx>
#include <Aspect_NeutralWindow.hxx>

#include "core/mesh/MeshData.h"
#include "core/segmentation/SegmentationResult.h"

namespace m2c::gui {

class OcctViewWidget : public QWidget, protected AIS_ViewController {
    Q_OBJECT
public:
    explicit OcctViewWidget(QWidget* parent = nullptr);
    ~OcctViewWidget() override;

    const Handle(AIS_InteractiveContext)& context() const { return m_aisContext; }
    const Handle(V3d_View)& view() const { return m_view; }

    void fitAll();
    void setViewDirection(V3d_TypeOfOrientation orientation);

    void displayShape(const TopoDS_Shape& shape);
    void displayMesh(const m2c::MeshData& mesh,
                     const m2c::SegmentationResult* seg = nullptr);
    void clearAll();

    void syncCameraFrom(const OcctViewWidget* other);

signals:
    void faceSelected(int faceIndex);

protected:
    void paintEvent(QPaintEvent*) override;
    void resizeEvent(QResizeEvent*) override;
    void mousePressEvent(QMouseEvent*) override;
    void mouseReleaseEvent(QMouseEvent*) override;
    void mouseMoveEvent(QMouseEvent*) override;
    void wheelEvent(QWheelEvent*) override;

    QPaintEngine* paintEngine() const override { return nullptr; }

private:
    void initViewer();
    void initWindow();

    Handle(V3d_Viewer) m_viewer;
    Handle(V3d_View) m_view;
    Handle(AIS_InteractiveContext) m_aisContext;
    Handle(Aspect_NeutralWindow) m_window;

    bool m_initialized = false;

    // Mouse interaction state
    QPoint m_lastMousePos;
    Qt::MouseButtons m_mouseButtons;
};

} // namespace m2c::gui
