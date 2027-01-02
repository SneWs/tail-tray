#ifndef QMLSETTINGSADAPTER_H
#define QMLSETTINGSADAPTER_H

#include <QObject>
#include <QStringList>

class TailSettings;

/// Exposes the persisted preferences in TailSettings to QML.
///
/// Every property reads straight from TailSettings, so there is no cached copy to keep in
/// sync: the QML bindings re-read whenever `changed` is emitted. Writes come from the settings
/// pages; MainWindow keeps applying them to the daemon through syncSettingsFromUi().
class QmlSettingsAdapter final : public QObject {
    Q_OBJECT

    // General section
    Q_PROPERTY(bool allowIncomingConnections READ allowIncomingConnections WRITE setAllowIncomingConnections NOTIFY changed)
    Q_PROPERTY(bool useTailscaleDns READ useTailscaleDns WRITE setUseTailscaleDns NOTIFY changed)
    Q_PROPERTY(bool acceptRoutes READ acceptRoutes WRITE setAcceptRoutes NOTIFY changed)
    Q_PROPERTY(bool startOnLogin READ startOnLogin WRITE setStartOnLogin NOTIFY changed)

    // Auto update, only meaningful on platforms that support it
    Q_PROPERTY(bool autoUpdateTailscale READ autoUpdateTailscale WRITE setAutoUpdateTailscale NOTIFY changed)
    Q_PROPERTY(bool windowsBuild READ windowsBuild CONSTANT)

    // Exit node
    Q_PROPERTY(bool advertiseAsExitNode READ advertiseAsExitNode WRITE setAdvertiseAsExitNode NOTIFY changed)
    Q_PROPERTY(bool exitNodeAllowLanAccess READ exitNodeAllowLanAccess WRITE setExitNodeAllowLanAccess NOTIFY changed)

    // Tail drive
    Q_PROPERTY(bool tailDriveEnabled READ tailDriveEnabled WRITE setTailDriveEnabled NOTIFY changed)
    Q_PROPERTY(QString tailDriveMountPath READ tailDriveMountPath WRITE setTailDriveMountPath NOTIFY changed)

    // Tail drop and scripts
    Q_PROPERTY(QString tailFilesDefaultSavePath READ tailFilesDefaultSavePath WRITE setTailFilesDefaultSavePath NOTIFY changed)
    Q_PROPERTY(QString tailScriptFilesSavePath READ tailScriptFilesSavePath WRITE setTailScriptFilesSavePath NOTIFY changed)

    // Subnet router
    Q_PROPERTY(int advertisedRouteCount READ advertisedRouteCount NOTIFY changed)


    // Theme override
    Q_PROPERTY(QString preferedTheme READ preferedTheme WRITE setPreferedTheme NOTIFY changed)

public:
    explicit QmlSettingsAdapter(TailSettings& s, QObject* parent = nullptr);

    [[nodiscard]] bool allowIncomingConnections() const;
    void setAllowIncomingConnections(const bool enabled);

    [[nodiscard]] bool useTailscaleDns() const;
    void setUseTailscaleDns(const bool enabled);

    [[nodiscard]] bool acceptRoutes() const;
    void setAcceptRoutes(const bool enabled);

    [[nodiscard]] bool startOnLogin() const;
    void setStartOnLogin(const bool enabled);

    [[nodiscard]] bool autoUpdateTailscale() const;
    void setAutoUpdateTailscale(const bool enabled);

    [[nodiscard]] static bool windowsBuild();

    [[nodiscard]] bool advertiseAsExitNode() const;
    void setAdvertiseAsExitNode(const bool enabled);

    [[nodiscard]] bool exitNodeAllowLanAccess() const;
    void setExitNodeAllowLanAccess(const bool enabled);

    [[nodiscard]] bool tailDriveEnabled() const;
    void setTailDriveEnabled(const bool enabled);

    [[nodiscard]] QString tailDriveMountPath() const;
    void setTailDriveMountPath(const QString& path);

    [[nodiscard]] QString tailFilesDefaultSavePath() const;
    void setTailFilesDefaultSavePath(const QString& path);

    [[nodiscard]] QString tailScriptFilesSavePath() const;
    void setTailScriptFilesSavePath(const QString& path);

    /// Number of advertise routes the daemon has configured, so the settings page can show a count.
    Q_INVOKABLE int advertisedRouteCount() const;

    /// The advertise routes themselves, for the settings page's route list.
    Q_INVOKABLE QStringList advertisedRoutes() const;

    /// Mirrors the daemon's advertise routes in, so the settings page can show them. Called by
    /// MainWindow whenever it refreshes the settings.
    void setAdvertisedRoutes(const QStringList& routes);

    [[nodiscard]] QString preferedTheme() const;
    void setPreferedTheme(const QString& theme);

    /// The current theme override, for binding the QML property.
    [[nodiscard]] QString themeOverride() const;

signals:
    /// Emitted after any write so the QML bindings re-evaluate. The values are pulled from
    /// TailSettings on every read, so there is no cached state to keep in sync.
    void changed();

    /// Emitted only when the theme override changes, so MainWindow can refresh the tray icons
    /// and QML colours without re-running the full settings sync.
    void themeOverrideChanged();

private:
    TailSettings& settings;

    /// The advertise routes, mirrored from the daemon's current settings by MainWindow so the
    /// settings page can show them. The adapter has no runner of its own.
    QStringList m_advertisedRoutes{};

    /// Mirror of the last theme override, so we can tell real changes from no-ops.
    QString m_themeOverride;
};

#endif // QMLSETTINGSADAPTER_H
