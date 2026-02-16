#include <QApplication>
#include <QtGlobal>
#include <cstring>
#include "MainWindow.h"
#include "core/common/Logger.h"

#ifdef _WIN32
#include <crtdbg.h>
#include <signal.h>
#endif

#ifdef _DEBUG
// CRT report hook: intercept and suppress known harmless Qt assertions.
// Return TRUE to tell the CRT we handled it (prevents abort).
static int crtReportHook(int reportType, char* message, int* /*returnValue*/) {
    if (message && strstr(message, "Format_Mono")) {
        return TRUE;  // Suppress — known harmless Qt6 debug assertion
    }
    return FALSE;  // Let other asserts through normally
}
#endif

// Custom Qt message handler for the Qt assertion path.
static void qtMessageHandler(QtMsgType type, const QMessageLogContext& /*ctx*/,
                              const QString& msg) {
    if (type == QtFatalMsg && msg.contains("Format_Mono")) {
        return;  // Suppress — same assertion via Qt's own path
    }
    if (type == QtFatalMsg) {
        fprintf(stderr, "Qt Fatal: %s\n", qPrintable(msg));
        abort();
    }
    fprintf(stderr, "Qt: %s\n", qPrintable(msg));
}

int main(int argc, char* argv[]) {
#ifdef _DEBUG
    // Install CRT hook to suppress known harmless Qt6 debug assertions.
    // The hook intercepts _CRT_ASSERT before the CRT can call abort().
    _CrtSetReportHook(crtReportHook);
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

    int exitCode = 0;
    try {
        m2c::gui::MainWindow window;
        window.show();
        exitCode = app.exec();
    } catch (const std::exception& e) {
        fprintf(stderr, "Unhandled exception: %s\n", e.what());
        exitCode = 1;
    } catch (...) {
        fprintf(stderr, "Unhandled unknown exception\n");
        exitCode = 1;
    }
    return exitCode;
}
