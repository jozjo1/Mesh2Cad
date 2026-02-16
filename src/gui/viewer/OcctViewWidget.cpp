#include "OcctViewWidget.h"

#include <AIS_Shape.hxx>
#include <AIS_Triangulation.hxx>
#include <Aspect_DisplayConnection.hxx>
#include <OpenGl_GraphicDriver.hxx>
#include <Prs3d_ShadingAspect.hxx>
#include <Graphic3d_MaterialAspect.hxx>
#include <V3d_AmbientLight.hxx>
#include <V3d_DirectionalLight.hxx>
#include <Poly_Triangulation.hxx>
#include <TColgp_Array1OfPnt.hxx>
#include <Poly_Array1OfTriangle.hxx>
#include <Poly_Triangle.hxx>
#include <BRepMesh_IncrementalMesh.hxx>

#ifdef _WIN32
#include <WNT_Window.hxx>
#endif

namespace m2c::gui {

OcctViewWidget::OcctViewWidget(QWidget* parent)
    : QWidget(parent)
{
    setAttribute(Qt::WA_PaintOnScreen);
    setAttribute(Qt::WA_NoSystemBackground);
    setAttribute(Qt::WA_NativeWindow);
    setAutoFillBackground(false);

    setMouseTracking(true);
    setFocusPolicy(Qt::StrongFocus);
    setMinimumSize(200, 200);
}

OcctViewWidget::~OcctViewWidget() {
    if (!m_view.IsNull()) {
        m_view->Remove();
    }
}

void OcctViewWidget::initViewer() {
    if (m_initialized) return;

    // Create graphic driver
    Handle(Aspect_DisplayConnection) displayConnection = new Aspect_DisplayConnection();
    Handle(OpenGl_GraphicDriver) graphicDriver = new OpenGl_GraphicDriver(displayConnection);

    // Create viewer
    m_viewer = new V3d_Viewer(graphicDriver);
    m_viewer->SetDefaultLights();
    m_viewer->SetLightOn();
    m_viewer->SetDefaultTypeOfView(V3d_PERSPECTIVE);

    // Add lights
    Handle(V3d_AmbientLight) ambientLight = new V3d_AmbientLight();
    ambientLight->SetIntensity(0.3f);
    m_viewer->AddLight(ambientLight);

    Handle(V3d_DirectionalLight) dirLight = new V3d_DirectionalLight(
        V3d_Zneg, Quantity_NOC_WHITE, Standard_True);
    m_viewer->AddLight(dirLight);
    m_viewer->SetLightOn(dirLight);

    // Create AIS context
    m_aisContext = new AIS_InteractiveContext(m_viewer);
    m_aisContext->SetDisplayMode(AIS_Shaded, Standard_True);
    m_aisContext->SetAutoActivateSelection(true);

    // Set up default drawer
    Handle(Prs3d_Drawer) drawer = m_aisContext->DefaultDrawer();
    drawer->SetFaceBoundaryDraw(true);

    initWindow();
    m_initialized = true;
}

void OcctViewWidget::initWindow() {
    // Create the view
    m_view = m_viewer->CreateView();

#ifdef _WIN32
    Handle(WNT_Window) wntWindow = new WNT_Window(
        reinterpret_cast<Aspect_Handle>(winId()));
    m_view->SetWindow(wntWindow);
    if (!wntWindow->IsMapped()) {
        wntWindow->Map();
    }
#else
    // For other platforms, use neutral window
    m_window = new Aspect_NeutralWindow();
    m_window->SetSize(width(), height());
    m_view->SetWindow(m_window);
#endif

    // Set background
    Quantity_Color bgColor(0.2, 0.2, 0.25, Quantity_TOC_RGB);
    m_view->SetBackgroundColor(bgColor);
    m_view->TriedronDisplay(Aspect_TOTP_LEFT_LOWER, Quantity_NOC_WHITE, 0.1);

    m_view->MustBeResized();
}

void OcctViewWidget::paintEvent(QPaintEvent*) {
    if (!m_initialized) {
        initViewer();
    }
    if (!m_view.IsNull()) {
        m_view->Redraw();
    }
}

void OcctViewWidget::resizeEvent(QResizeEvent*) {
    if (!m_view.IsNull()) {
        m_view->MustBeResized();
    }
}

void OcctViewWidget::mousePressEvent(QMouseEvent* event) {
    m_lastMousePos = event->pos();
    m_mouseButtons = event->buttons();
}

void OcctViewWidget::mouseReleaseEvent(QMouseEvent* event) {
    m_mouseButtons = event->buttons();

    if (event->button() == Qt::LeftButton) {
        // Selection
        if (!m_aisContext.IsNull()) {
            m_aisContext->MoveTo(event->pos().x(), event->pos().y(), m_view, true);
            m_aisContext->Select(true);
        }
    }
}

void OcctViewWidget::mouseMoveEvent(QMouseEvent* event) {
    QPoint delta = event->pos() - m_lastMousePos;

    if (m_mouseButtons & Qt::MiddleButton) {
        // Rotation
        if (!m_view.IsNull()) {
            m_view->Rotation(event->pos().x(), event->pos().y());
        }
    } else if (m_mouseButtons & Qt::RightButton) {
        // Pan
        if (!m_view.IsNull()) {
            m_view->Pan(delta.x(), -delta.y());
        }
    } else if (m_mouseButtons == Qt::NoButton) {
        // Highlighting
        if (!m_aisContext.IsNull()) {
            m_aisContext->MoveTo(event->pos().x(), event->pos().y(), m_view, true);
        }
    }

    if (m_mouseButtons & Qt::MiddleButton) {
        if (!m_view.IsNull()) {
            m_view->StartRotation(event->pos().x(), event->pos().y());
        }
    }

    m_lastMousePos = event->pos();
}

void OcctViewWidget::wheelEvent(QWheelEvent* event) {
    if (m_view.IsNull()) return;

    double delta = event->angleDelta().y();
    double factor = (delta > 0) ? 1.1 : 0.9;

    m_view->SetZoom(factor);
    m_view->Redraw();
}

void OcctViewWidget::fitAll() {
    if (!m_view.IsNull()) {
        m_view->FitAll();
        m_view->ZFitAll();
        m_view->Redraw();
    }
}

void OcctViewWidget::setViewDirection(V3d_TypeOfOrientation orientation) {
    if (!m_view.IsNull()) {
        m_view->SetProj(orientation);
        m_view->FitAll();
        m_view->Redraw();
    }
}

void OcctViewWidget::displayShape(const TopoDS_Shape& shape) {
    if (!m_initialized) initViewer();
    if (shape.IsNull() || m_aisContext.IsNull()) return;

    // Mesh the shape for display
    BRepMesh_IncrementalMesh mesher(shape, 0.1);

    Handle(AIS_Shape) aisShape = new AIS_Shape(shape);
    aisShape->SetDisplayMode(AIS_Shaded);

    // Set material
    Graphic3d_MaterialAspect mat(Graphic3d_NOM_ALUMINIUM);
    aisShape->SetMaterial(mat);

    m_aisContext->Display(aisShape, AIS_Shaded, 0, true);
    fitAll();
}

void OcctViewWidget::displayMesh(const m2c::MeshData& mesh,
                                   const m2c::SegmentationResult* seg) {
    if (!m_initialized) initViewer();
    if (mesh.faceCount() == 0 || m_aisContext.IsNull()) return;

    // Build an OCCT triangulation from our mesh
    int nv = static_cast<int>(mesh.vertexCount());
    int nf = static_cast<int>(mesh.faceCount());

    TColgp_Array1OfPnt nodes(1, nv);
    for (int i = 0; i < nv; ++i) {
        nodes.SetValue(i + 1, gp_Pnt(
            mesh.vertices[i].x(), mesh.vertices[i].y(), mesh.vertices[i].z()));
    }

    Poly_Array1OfTriangle triangles(1, nf);
    for (int i = 0; i < nf; ++i) {
        triangles.SetValue(i + 1, Poly_Triangle(
            mesh.faces[i].v[0] + 1,
            mesh.faces[i].v[1] + 1,
            mesh.faces[i].v[2] + 1));
    }

    Handle(Poly_Triangulation) polyTri = new Poly_Triangulation(nodes, triangles);

    Handle(AIS_Triangulation) aisTri = new AIS_Triangulation(polyTri);

    // If segmentation is available, color faces by region
    if (seg && !seg->faceRegionMap.empty()) {
        Handle(TColStd_HArray1OfInteger) colorIndices =
            new TColStd_HArray1OfInteger(1, nf);

        for (int i = 0; i < nf; ++i) {
            int regionIdx = seg->faceRegionMap[i];
            if (regionIdx >= 0 && regionIdx < seg->regionCount()) {
                const Vec3f& c = seg->regions[regionIdx].color;
                // Pack RGB into integer
                int r = static_cast<int>(c.x() * 255);
                int g = static_cast<int>(c.y() * 255);
                int b = static_cast<int>(c.z() * 255);
                colorIndices->SetValue(i + 1, (r << 16) | (g << 8) | b);
            } else {
                colorIndices->SetValue(i + 1, 0x808080);
            }
        }
        // Note: AIS_Triangulation color support depends on OCCT version
        // This is a simplified approach; full coloring may require custom AIS object
    }

    m_aisContext->Display(aisTri, true);
    fitAll();
}

void OcctViewWidget::clearAll() {
    if (!m_aisContext.IsNull()) {
        m_aisContext->RemoveAll(true);
    }
}

void OcctViewWidget::syncCameraFrom(const OcctViewWidget* other) {
    if (!other || other->m_view.IsNull() || m_view.IsNull()) return;

    Handle(Graphic3d_Camera) srcCam = other->m_view->Camera();
    Handle(Graphic3d_Camera) dstCam = m_view->Camera();
    dstCam->Copy(srcCam);
    m_view->Redraw();
}

} // namespace m2c::gui
