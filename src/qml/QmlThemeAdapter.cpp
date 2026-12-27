#include "QmlThemeAdapter.h"

#include "../ThemeManager.h"

QmlThemeAdapter::QmlThemeAdapter(ThemeManager& tm, QObject* parent)
    : QObject(parent)
    , themeManager(tm) { }

bool QmlThemeAdapter::isDarkMode() const {
    return themeManager.isDarkMode();
}

void QmlThemeAdapter::refresh() {
    emit themeChanged();
}
