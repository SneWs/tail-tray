#include "MainWindow.h"
#include "SingleApplicationImpl.h"
#include "ScriptManager.h"

#include <QApplication>
#include <QDebug>
#include <QDir>
#include <QLocale>
#include <QMainWindow>
#include <QOffscreenSurface>
#include <QOpenGLContext>
#include <QQuickWidget>
#include <QQuickWindow>
#include <QSGRendererInterface>
#include <QTranslator>

#if defined(WINDOWS_BUILD)
#    include <windows.h>
#endif

namespace {
#if defined(WINDOWS_BUILD)
    /// Attaches a console to the process so qDebug()/qWarning() output is visible when the app is
    /// started from a terminal. Release MSVC builds are GUI subsystem applications, so stdout and
    /// stderr go nowhere unless a console is allocated; without this the white-window reports came
    /// in with no log at all. Harmless when a console already exists (returns FALSE, errno set).
    void attachConsoleIfNeeded() {
        if (GetConsoleWindow() == nullptr) {
            AllocConsole();

            // Point the C runtime's std handles at the new console so qDebug's output lands there.
            FILE* console = nullptr;
            freopen_s(&console, "CONOUT$", "w", stdout);
            freopen_s(&console, "CONOUT$", "w", stderr);
        }
    }
#endif
    /// True when the platform can actually create a GL context. RDP sessions and some VMs hand
    /// out an X server whose GLX rejects every context, which makes QRhiGles2 fail deep inside
    /// the quick widget's backing store; probing up front lets the app fall back to software
    /// rendering instead of crashing on the first paint.
    bool hasWorkingGl() {
        QOffscreenSurface surface(nullptr);
        surface.create();

        if (!surface.isValid())
            return false;

        QOpenGLContext context;

        return context.create() && context.isValid();
    }

    /// True once the probe's verdict has been checked against a real quick window.
    bool glBackendVerified = false;

    /// True when QT_QUICK_BACKEND was set deliberately (Windows forces software, or the user
    /// exported it). The verifier exists to second-guess the *probe's* answer, so when the
    /// backend was chosen on purpose there is nothing to correct and it stays out of the way.
    bool backendForced = false;

    /// Checks the startup GL probe against what a real quick window ended up using, and recreates
    /// the quick widget when they disagree. The probe runs before the platform integration is
    /// fully up (the tray icon and friends are not created yet), so on some machines — Windows
    /// in particular — its answer is wrong and the scene graph comes up blank. The QRhi backend
    /// can only be switched before the first QQuickWindow is created, so this runs on the quick
    /// window's first beforeRendering: the frame is being prepared but nothing has been presented
    /// yet, so dropping the window and rebuilding it on the other backend is invisible.
    void verifyGlBackend(QQuickWindow* quickWindow) {
        if (glBackendVerified || backendForced || quickWindow == nullptr)
            return;

        glBackendVerified = true;

        const bool hasGlBackend = QQuickWindow::graphicsApi() != QSGRendererInterface::Software;

        if (hasWorkingGl() == hasGlBackend)
            return; // Probe and reality agree

        qputenv("QT_QUICK_BACKEND", hasGlBackend ? "opengl" : "software");

        qDebug() << "GL backend probe was wrong, recreating the quick window with"
                 << (hasGlBackend ? "hardware rendering" : "software rendering");

        // The quick window lives inside the QQuickWidget's internal container, which sits in the
        // main window's central widget. Walk up until a MainWindow shows up rather than assuming a
        // fixed parent chain — QQuickWidget reparents its window through private helpers.
        for (QObject* parent = quickWindow->parent(); parent != nullptr; parent = parent->parent()) {
            if (auto* mainWindow = qobject_cast<MainWindow*>(parent)) {
                mainWindow->recreateQuickWidget();

                quickWindow->deleteLater();

                break;
            }
        }
    }

    /// Connects the backend verification to the quick window inside the app's single QQuickWidget.
    /// The connection lives here so main.cpp owns the whole probe/recreate story instead of
    /// MainWindow having to know about it. The quick window is built lazily on the widget's first
    /// polish/show, so wait for the widget to report Ready (which happens once its quick window
    /// exists and has loaded the scene) rather than assuming it is there.
    void installBackendVerifier(QQuickWidget* quickWidget) {
        auto connectWindow = [](QQuickWindow* quickWindow) {
            QObject::connect(quickWindow, &QQuickWindow::beforeRendering, quickWindow,
                             [quickWindow]() { verifyGlBackend(quickWindow); });
        };

        // QQuickWidget::quickWindow() is the accessor for its internal window; findChild() does
        // not reliably see it (the window is parented to the widget's internal QQuickWindowContainer).
        if (QQuickWindow* quickWindow = quickWidget->quickWindow()) {
            connectWindow(quickWindow);

            return;
        }

        // statusChanged(Ready) fires after the internal quick window has been created and the
        // scene loaded — by then quickWindow() returns it. The connection is owned by the widget,
        // so a recreated quick widget simply gets verified again (harmlessly: verifyGlBackend runs
        // once).
        QObject::connect(quickWidget, &QQuickWidget::statusChanged, quickWidget, [connectWindow,
                             quickWidget](QQuickWidget::Status status) {
            if (status != QQuickWidget::Ready)
                return;

            if (QQuickWindow* quickWindow = quickWidget->quickWindow()) {
                connectWindow(quickWindow);
            }
        });
    }
}

int main(int argc, char** argv) {
#if defined(WINDOWS_BUILD)
    attachConsoleIfNeeded();
#endif

    QCoreApplication::setOrganizationName("grenangen");
    QCoreApplication::setOrganizationDomain("grenangen.se");
    QCoreApplication::setApplicationName("tail-tray");

    SingleApplicationImpl a(argc, argv);

    if (!a.claimInstance()) {
        // --background (for autostart) only makes sure tail-tray runs, so the window stays put
        if (!QCoreApplication::arguments().contains("--background")) {
            qDebug() << "Already running, asking that instance to show its window";
            SingleApplicationImpl::activateRunningInstance();
        }
        return 0;
    }

    // The quick widget renders through the top-level window's backing store, whose RHI support
    // creates a temporary GL context. On sessions without working GLX that creation fails and
    // every paint crashes in rhiFlush; fall back to the software scene graph so it still shows.
    // The probe needs the platform plugin, hence after the application object exists but before
    // any quick window is created.
#if defined(WINDOWS_BUILD)
    // On Windows the default QRhi backend is Direct3D 11, and QQuickWidget's offscreen
    // render-into-a-framebuffer-object path is unreliable there (QTBUG-123551, QTBUG-120051):
    // the scene graph comes up but presents a blank/white window, typically on machines without
    // proper GPU acceleration (RDP sessions, VMs, older drivers). The startup GL probe cannot
    // catch this — it creates an OpenGL context, while the quick window actually uses D3D11, so
    // both "agree" on hardware while the widget still renders white. The app is a lightweight tray
    // UI rendered offscreen anyway, so request the software scene graph up front. An explicit
    // QT_QUICK_BACKEND (exported by the user, or set by a parent process) still wins.
    if (qEnvironmentVariableIsEmpty("QT_QUICK_BACKEND"))
        qputenv("QT_QUICK_BACKEND", "software");

    backendForced = true; // Chosen deliberately (or by the user); the verifier must not override.
#else
    if (qEnvironmentVariableIsEmpty("QT_QUICK_BACKEND")) {
        if (!hasWorkingGl())
            qputenv("QT_QUICK_BACKEND", "software");
    } else {
        backendForced = true; // User chose the backend; do not second-guess it.
    }
#endif

    QApplication::setQuitOnLastWindowClosed(false);

    // Locale setup
    QLocale locale = QLocale::C;
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--locale") == 0) {
            locale = QLocale(argv[++i]);
        }
    }

    // No valid/or none given for locale at startup
    if (locale == QLocale::C) {
        locale = QLocale::system();
    }
    else {
        // Set as default
        QLocale::setDefault(locale);
    }

    qDebug() << "Will use locale: " << locale.name() << "for application";

    // Setup and load translations
    QString translationDirRoot = QApplication::applicationDirPath();
#if defined(TRANSLATIONS_DIR)
    qDebug() << "Using TRANSLATION_DIR from cmake compile definition!";
    translationDirRoot = TRANSLATIONS_DIR;
#endif

    qDebug() << "Translation dir: " << translationDirRoot;

    QTranslator translator;

    // Try to load
    auto didLoad = translator.load(locale, "tail_tray", "_", translationDirRoot);
    if (didLoad) {
        QCoreApplication::installTranslator(&translator);
    }
    else {
        // Load from fallback, eg same path as the binary is located at
        didLoad = translator.load(locale, "tail_tray", "_",
            QApplication::applicationDirPath());

        if (didLoad) {
            QCoreApplication::installTranslator(&translator);
        }
        else {
            qDebug() << "Failed to load translations from all known locations";
        }
    }

    MainWindow w;
    QObject::connect(&a, &SingleApplicationImpl::activationRequested, &w, [&w]() { w.showWindow(); });

    // Cross-check the GL probe against a real quick window as soon as one exists; see
    /// verifyGlBackend() for why the check cannot run any earlier.
    installBackendVerifier(w.quickWidgetPtr());

	// HACK: Workaround to make sure that the tray icon is updated correctly when style/theme changes
    {
        w.show();
        if (!qEnvironmentVariableIsSet("TAIL_TRAY_STAY_VISIBLE")) {
            QTimer::singleShot(100, &w, [&w]() {
                w.hide();
            });
        }
    }

    auto ec = a.exec();
    return ec;
}
