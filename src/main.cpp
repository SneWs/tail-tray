#include "MainWindow.h"
#include "SingleApplicationImpl.h"
#include "ScriptManager.h"

#include <QApplication>
#include <QDir>
#include <QLocale>
#include <QOffscreenSurface>
#include <QOpenGLContext>
#include <QTranslator>

namespace {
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
}

int main(int argc, char** argv) {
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
    if (qEnvironmentVariableIsEmpty("QT_QUICK_BACKEND") && !hasWorkingGl())
        qputenv("QT_QUICK_BACKEND", "software");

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
