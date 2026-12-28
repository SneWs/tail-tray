#include "QmlSettingsAdapter.h"

#include "../TailSettings.h"

QmlSettingsAdapter::QmlSettingsAdapter(TailSettings& s, QObject* parent)
    : QObject(parent)
    , settings(s)
    , m_themeOverride(settings.preferedTheme()) { }

bool QmlSettingsAdapter::allowIncomingConnections() const {
    return settings.allowIncomingConnections();
}

void QmlSettingsAdapter::setAllowIncomingConnections(const bool enabled) {
    settings.allowIncomingConnections(enabled);

    emit changed();
}

bool QmlSettingsAdapter::useTailscaleDns() const {
    return settings.useTailscaleDns();
}

void QmlSettingsAdapter::setUseTailscaleDns(const bool enabled) {
    settings.useTailscaleDns(enabled);

    emit changed();
}

bool QmlSettingsAdapter::acceptRoutes() const {
    return settings.acceptRoutes();
}

void QmlSettingsAdapter::setAcceptRoutes(const bool enabled) {
    settings.acceptRoutes(enabled);

    emit changed();
}

bool QmlSettingsAdapter::startOnLogin() const {
    return settings.startOnLogin();
}

void QmlSettingsAdapter::setStartOnLogin(const bool enabled) {
    settings.startOnLogin(enabled);

    emit changed();
}

bool QmlSettingsAdapter::autoUpdateTailscale() const {
    return settings.autoUpdateTailscale();
}

void QmlSettingsAdapter::setAutoUpdateTailscale(const bool enabled) {
    settings.autoUpdateTailscale(enabled);

    emit changed();
}

bool QmlSettingsAdapter::windowsBuild() {
#if defined(WINDOWS_BUILD)
    return true;
#else
    return false;
#endif
}

bool QmlSettingsAdapter::advertiseAsExitNode() const {
    return settings.advertiseAsExitNode();
}

void QmlSettingsAdapter::setAdvertiseAsExitNode(const bool enabled) {
    settings.advertiseAsExitNode(enabled);

    emit changed();
}

bool QmlSettingsAdapter::exitNodeAllowLanAccess() const {
    return settings.exitNodeAllowLanAccess();
}

void QmlSettingsAdapter::setExitNodeAllowLanAccess(const bool enabled) {
    settings.exitNodeAllowLanAccess(enabled);

    emit changed();
}

bool QmlSettingsAdapter::tailDriveEnabled() const {
    return settings.tailDriveEnabled();
}

void QmlSettingsAdapter::setTailDriveEnabled(const bool enabled) {
    settings.tailDriveEnabled(enabled);

    emit changed();
}

QString QmlSettingsAdapter::tailDriveMountPath() const {
    return settings.tailDriveMountPath();
}

void QmlSettingsAdapter::setTailDriveMountPath(const QString& path) {
    settings.tailDriveMountPath(path);

    emit changed();
}

QString QmlSettingsAdapter::tailFilesDefaultSavePath() const {
    return settings.tailFilesDefaultSavePath();
}

void QmlSettingsAdapter::setTailFilesDefaultSavePath(const QString& path) {
    settings.tailFilesDefaultSavePath(path);

    emit changed();
}

QString QmlSettingsAdapter::tailScriptFilesSavePath() const {
    return settings.tailScriptFilesSavePath();
}

void QmlSettingsAdapter::setTailScriptFilesSavePath(const QString& path) {
    settings.tailScriptFilesSavePath(path);

    emit changed();
}

int QmlSettingsAdapter::advertisedRouteCount() const {
    return m_advertisedRoutes.count();
}

QStringList QmlSettingsAdapter::advertisedRoutes() const {
    return m_advertisedRoutes;
}

void QmlSettingsAdapter::setAdvertisedRoutes(const QStringList& routes) {
    if (m_advertisedRoutes == routes)
        return;

    m_advertisedRoutes = routes;

    emit changed();
}

QString QmlSettingsAdapter::preferedTheme() const {
    return settings.preferedTheme();
}

QString QmlSettingsAdapter::themeOverride() const {
    return settings.preferedTheme();
}

void QmlSettingsAdapter::setPreferedTheme(const QString& theme) {
    settings.preferedTheme(theme);

    emit changed();

    if (m_themeOverride != theme) {
        m_themeOverride = theme;
        emit themeOverrideChanged();
    }
}
