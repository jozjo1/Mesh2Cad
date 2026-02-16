#include <QApplication>
#include <QtGlobal>
#include <cstring>
#include "MainWindow.h"
#include "core/common/Logger.h"

#ifdef _WIN32
#include <crtdbg.h>
#endif

// Custom message handler to suppress known Qt debug assertions that are
// harmless but pop up modal dialogs (e.g., Format_Mono bitmap assert
// in qpixmap_win.cpp when Qt renders platform icons on Windows).
static void qtMessageHandler(QtMsgType type, const QMessageLogContext& ctx,
                              const QString& msg) {
    // Suppress the known harmless Format_Mono assertion from Qt's Windows pixmap code
    if (type == QtFatalMsg && msg.contains("Format_Mono")) {
        return;  // Ignore — this is a Qt internal debug check, not our bug
    }
    // Default behavior for everything else
    if (type == QtFatalMsg) {
        fprintf(stderr, "Qt Fatal: %s\n", qPrintable(msg));
        abort();
    }
    fprintf(stderr, "Qt: %s\n", qPrintable(msg));
}

int main(int argc, char* argv[]) {
#ifdef _DEBUG
    // Suppress MSVC CRT debug assertion dialogs from Qt6 debug DLLs.
    // Qt6Cored.dll triggers a harmless Format_Mono assert in qpixmap_win.cpp
    // when rendering platform icons. Route asserts to stderr instead of popups.
    _CrtSetReportMode(_CRT_ASSERT, _CRTDBG_MODE_FILE);
    _CrtSetReportFile(_CRT_ASSERT, _CRTDBG_FILE_STDERR);
    _CrtSetReportMode(_CRT_ERROR, _CRTDBG_MODE_FILE);
    _CrtSetReportFile(_CRT_ERROR, _CRTDBG_FILE_STDERR);
#endif

    qInstallMessageHandler(qtMessageHandler);

    QApplication app(argc, argv);
    app.setApplicationName("Mesh2Cad");
    app.setApplicationVersion("0.1.0");
    app.setOrganizationName("Mesh2Cad");

    // Initialize logger
    m2c::Logger::init();

    // Apply dark theme
    app.setStyleSheet(R"(
        QMainWindow { background: #2b2b2b; }
        QDockWidget { color: #ccc; }
        QDockWidget::title {
            background: #333;
            text-align: center;
            padding: 4px;
        }
        QMenuBar { background: #333; color: #ccc; }
        QMenuBar::item:selected { background: #555; }
        QMenu { background: #333; color: #ccc; }
        QMenu::item:selected { background: #555; }
        QToolBar { background: #333; border: none; spacing: 4px; padding: 2px; }
        QStatusBar { background: #333; color: #888; }
        QPushButton {
            background: #444; color: #ccc; border: 1px solid #555;
            padding: 4px 12px; border-radius: 3px;
        }
        QPushButton:hover { background: #555; }
        QPushButton:pressed { background: #666; }
        QPushButton:disabled { background: #333; color: #666; }
        QLineEdit {
            background: #3a3a3a; color: #ccc; border: 1px solid #555;
            padding: 4px; border-radius: 3px;
        }
        QComboBox {
            background: #3a3a3a; color: #ccc; border: 1px solid #555;
            padding: 4px;
        }
        QComboBox QAbstractItemView { background: #3a3a3a; color: #ccc; }
        QSpinBox, QDoubleSpinBox {
            background: #3a3a3a; color: #ccc; border: 1px solid #555;
        }
        QProgressBar {
            border: 1px solid #555; border-radius: 3px;
            text-align: center; background: #333; color: #ccc;
        }
        QProgressBar::chunk { background: #2a6; border-radius: 2px; }
        QListWidget {
            background: #2a2a2a; color: #ccc; border: 1px solid #444;
        }
        QListWidget::item:selected { background: #446; }
        QGroupBox {
            border: 1px solid #555; border-radius: 4px;
            margin-top: 8px; padding-top: 8px; color: #aaa;
        }
        QGroupBox::title {
            subcontrol-origin: margin;
            left: 10px; padding: 0 3px;
        }
        QLabel { color: #ccc; }
        QSplitter::handle { background: #444; }
        QTabBar::tab {
            background: #333; color: #888; padding: 6px 12px; border: 1px solid #444;
        }
        QTabBar::tab:selected { background: #444; color: #ccc; }
    )");

    m2c::gui::MainWindow window;
    window.show();

    return app.exec();
}
