#include "ThemeManager.h"

#include <QGuiApplication>
#include <QPalette>
#include <QProcess>
#include <QSettings>
#include <QStyleHints>

ThemeManager::ThemeManager(QObject* parent)
    : QObject(parent)
    , themeOverride("") { }

ThemeManager::~ThemeManager() = default;

void ThemeManager::setOverride(const QString& theme) {
    if (themeOverride == theme) {
        return;
    }

    themeOverride = theme;
    emit themeChanged();
}

void ThemeManager::refreshPlatformTheme() {
    platformDarkModeCached = false;
}

bool ThemeManager::detectPlatformDarkMode() const {
    if (platformDarkModeCached) {
        return platformDarkModeValue;
    }

    bool isDark = false;
    bool detected = false;

    // 1. Ask the desktop directly (GNOME/Mint/Cinnamon store this in gsettings). This is
    //    the authoritative source when a platform theme plugin is NOT loaded — otherwise
    //    Qt's palette stays stock-light no matter what the desktop theme says.
    QProcess gset;
    gset.start("gsettings", {"get", "org.gnome.desktop.interface", "color-scheme"});
    if (gset.waitForFinished(500)) {
        const QString scheme = QString::fromUtf8(gset.readAllStandardOutput()).trimmed();
        if (scheme == QLatin1String("'prefer-dark'")) {
            isDark = true;
            detected = true;
        } else if (scheme == QLatin1String("'prefer-light'")) {
            isDark = false;
            detected = true;
        } else if (scheme == QLatin1String("'default'")) {
            // 'default' — check the gtk theme name for a dark hint.
            QProcess gsetTheme;
            gsetTheme.start("gsettings", {"get", "org.gnome.desktop.interface", "gtk-theme"});
            if (gsetTheme.waitForFinished(500)) {
                const QString gtkTheme =
                    QString::fromUtf8(gsetTheme.readAllStandardOutput()).trimmed();
                isDark = gtkTheme.contains(QLatin1String("dark"), Qt::CaseInsensitive);
                detected = true;
            }
        }
    }

    // 2. No gsettings (non-GNOME desktop, or missing binary): fall back to the application
    //    palette. It follows the active style, so a loaded platform theme (gtk3 etc.) is
    //    reflected here. Dark mode means light text on a dark background. A default-
    //    constructed palette would not work — that was the old bug: it always compared
    //    light-on-light and reported "light" forever.
    if (!detected) {
        const QPalette appPalette = qApp->palette();
        const auto textLightness = appPalette.color(QPalette::WindowText).lightness();
        const auto windowLightness = appPalette.color(QPalette::Window).lightness();
        if (windowLightness > 0) {
            isDark = textLightness >= windowLightness;
        }
    }

    platformDarkModeCached = true;
    platformDarkModeValue = isDark;
    return isDark;
}

bool ThemeManager::isDarkMode() const {
    if (themeOverride.length() > 1) {
        return !(themeOverride != "dark");
    }

#if QT_VERSION >= QT_VERSION_CHECK(6, 5, 0)
    const auto scheme = QGuiApplication::styleHints()->colorScheme();
    return scheme == Qt::ColorScheme::Dark;
#else
    return detectPlatformDarkMode();
#endif // QT_VERSION
}

QIcon ThemeManager::getConnectedTrayIcon() const {
  if (isDarkMode()) {
    if (darkOnIcon.isNull()) {
      darkOnIcon = QIcon(":/tray/dark-on");
    }
    return darkOnIcon;
  }

  if (lightOnIcon.isNull()) {
    lightOnIcon = QIcon(":/tray/light-on");
  }
  return lightOnIcon;
}

QIcon ThemeManager::getDisconnectedTrayIcon() const {
  if (isDarkMode()) {
    if (darkOffIcon.isNull()) {
      darkOffIcon = QIcon(":/tray/dark-off");
    }
    return darkOffIcon;
  }

  if (lightOffIcon.isNull()) {
    lightOffIcon = QIcon(":/tray/light-off");
  }
  return lightOffIcon;
}
