#include "QmlAppAdapter.h"

#include "../MainWindow.h"
#include "../Version.h"

#include <QFileDialog>

QmlAppAdapter::QmlAppAdapter(QObject* parent)
    : QObject(parent)
    , m_tailTrayVersion(QStringLiteral("Version ") + TAIL_TRAY_VERSION) { }

void QmlAppAdapter::setConnected(const bool connected) {
    if (m_connected == connected)
        return;

    m_connected = connected;

    emit connectionChanged();
}

bool QmlAppAdapter::tailDriveAvailable() {
#if defined(DAVFS_ENABLED)
    return true;
#else
    return false;
#endif
}

void QmlAppAdapter::setTailscaleVersion(const QString& version) {
    if (m_tailscaleVersion == version)
        return;

    m_tailscaleVersion = version;

    emit versionChanged();
}

void QmlAppAdapter::close() {
    if (auto* wnd = qobject_cast<MainWindow*>(parent()))
        wnd->settingsClosed();
}

QString QmlAppAdapter::selectFolder(const QString& title, const QString& currentPath) {
    QFileDialog dlg(nullptr, title, currentPath);
    dlg.setFileMode(QFileDialog::FileMode::Directory);
    dlg.setAcceptMode(QFileDialog::AcceptMode::AcceptOpen);
    dlg.setOption(QFileDialog::Option::ShowDirsOnly, true);

    const auto result = dlg.exec();
    if (result != QFileDialog::Accepted)
        return {};

    const auto& selection = dlg.selectedFiles();
    if (selection.isEmpty())
        return {};

    return selection.first().trimmed();
}

QString QmlAppAdapter::selectTailDriveMountPath(const QString& currentPath) {
    return selectFolder(QStringLiteral("Select mount path"), currentPath);
}

void QmlAppAdapter::startListeningForIncomingFiles() {
    if (auto* wnd = qobject_cast<MainWindow*>(parent()))
        wnd->startListeningForIncomingFiles();
}

void QmlAppAdapter::showAdvertiseRoutesDialog() {
    if (auto* wnd = qobject_cast<MainWindow*>(parent()))
        wnd->showAdvertiseRoutesDialog();
}

void QmlAppAdapter::showDnsSettingsDialog() {
    if (auto* wnd = qobject_cast<MainWindow*>(parent()))
        wnd->showDnsSettingsDialog();
}
