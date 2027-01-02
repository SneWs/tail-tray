#ifndef QMLAPPADAPTER_H
#define QMLAPPADAPTER_H

#include <QObject>

/// Exposes the window-level actions and state that the QML pages need, but that belong to
/// MainWindow rather than to any single adapter.
///
/// This covers the Close button, the folder pickers on the settings page, and the version strings
/// on the About page. It also carries the connection state that decides which tabs are enabled,
/// since that is a window concern rather than an account one.
class QmlAppAdapter final : public QObject {
    Q_OBJECT

    /// True when the tailnet is connected, which is what enables the non-Account tabs.
    Q_PROPERTY(bool connected READ connected NOTIFY connectionChanged)

    /// True when tail drive is available at all, ie compiled in. The Tail Drive tab and the
    /// settings row are only shown then.
    Q_PROPERTY(bool tailDriveAvailable READ tailDriveAvailable CONSTANT)

    /// The version strings shown on the About page.
    Q_PROPERTY(QString tailTrayVersion READ tailTrayVersion CONSTANT)
    Q_PROPERTY(QString tailscaleVersion READ tailscaleVersion NOTIFY versionChanged)

public:
    explicit QmlAppAdapter(QObject* parent = nullptr);

    [[nodiscard]] bool connected() const { return m_connected; }
    void setConnected(const bool connected);

    [[nodiscard]] static bool tailDriveAvailable();

    [[nodiscard]] QString tailTrayVersion() const { return m_tailTrayVersion; }

    [[nodiscard]] QString tailscaleVersion() const { return m_tailscaleVersion; }
    void setTailscaleVersion(const QString& version);

    /// Asks MainWindow to sync the settings and hide itself, as btnSettingsClose did.
    Q_INVOKABLE void close();

    /// Opens a folder picker for the given current path and returns the selection, or an empty
    /// string when cancelled. `title` is the dialog caption.
    Q_INVOKABLE QString selectFolder(const QString& title, const QString& currentPath);

    /// Like selectFolder() but for the Tail Drive mount path, which keeps its own caption.
    Q_INVOKABLE QString selectTailDriveMountPath(const QString& currentPath);

    /// Asks MainWindow to restart the incoming file receiver, as the widget did right after a
    /// save-path change.
    Q_INVOKABLE void startListeningForIncomingFiles();

    /// Asks MainWindow to open the advertise routes dialog.
    Q_INVOKABLE void showAdvertiseRoutesDialog();

    /// Asks MainWindow to open the DNS settings dialog.
    Q_INVOKABLE void showDnsSettingsDialog();

signals:
    void connectionChanged();
    void versionChanged();

private:
    bool m_connected = false;
    QString m_tailTrayVersion{};
    QString m_tailscaleVersion{};
};

#endif // QMLAPPADAPTER_H
