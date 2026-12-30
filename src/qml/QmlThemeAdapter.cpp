#include "QmlThemeAdapter.h"

#include "../ThemeManager.h"

QmlThemeAdapter::QmlThemeAdapter(ThemeManager& tm, QObject* parent)
    : QObject(parent)
    , themeManager(tm) {
    // Every ThemeManager change (override set, platform theme refreshed) re-emits here so the
    // QML bindings on isDarkMode re-evaluate. Without this the override combo wrote through but
    // nothing told the UI to repaint its colours.
    connect(&themeManager, &ThemeManager::themeChanged, this, &QmlThemeAdapter::refresh);
}

bool QmlThemeAdapter::isDarkMode() const {
    return themeManager.isDarkMode();
}

void QmlThemeAdapter::refresh() {
    emit themeChanged();
}
