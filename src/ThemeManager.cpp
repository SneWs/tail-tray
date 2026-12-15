#include "ThemeManager.h"

#include <QGuiApplication>
#include <QPalette>
#include <QStyleHints>

ThemeManager::ThemeManager()
    : themeOverride("")
{ }

ThemeManager::~ThemeManager() = default;

void ThemeManager::setOverride(const QString& theme) {
    themeOverride = theme;
}

bool ThemeManager::isDarkMode() const {
    if (themeOverride.length() > 1) {
        return !(themeOverride != "dark");
    }

#if QT_VERSION >= QT_VERSION_CHECK(6, 5, 0)
  const auto scheme = QGuiApplication::styleHints()->colorScheme();
  return scheme == Qt::ColorScheme::Dark;
#else
  const QPalette defaultPalette;
  const auto text = defaultPalette.color(QPalette::WindowText);
  const auto window = defaultPalette.color(QPalette::Window);
  return text.lightness() > window.lightness();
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
