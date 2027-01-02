#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <memory>

#include <QMainWindow>
#include <QNetworkInformation>
#include <QMap>
#include <QDateTime>

#include "TailRunner.h"
#include "TailSettings.h"
#include "TrayMenuManager.h"
#include "TailFileReceiver.h"
#include "NetworkStateMonitor.h"
#include "IpnWatcher.h"
#include "models/TailStatus.h"
#include "PleaseWaitDlg.h"
#include "NotificationsManager.h"
#include "ScriptManager.h"

#include "qml/QmlAccountAdapter.h"
#include "qml/QmlAppAdapter.h"
#include "qml/QmlDeviceAdapter.h"
#include "qml/QmlNetworkStatusAdapter.h"
#include "qml/QmlSettingsAdapter.h"
#include "qml/QmlTabController.h"
#include "qml/QmlThemeAdapter.h"

#if defined(DAVFS_ENABLED)
#include "qml/QmlTailDriveAdapter.h"
#endif

QT_BEGIN_NAMESPACE
class QQuickWidget;
QT_END_NAMESPACE

/// The main window. The content is a QML scene rendered through a QQuickWidget; everything the
/// pages need is reached through the adapters registered as context properties, so this class no
/// longer touches any generated widget UI.
class MainWindow : public QMainWindow
{
    Q_OBJECT
public:
    explicit MainWindow(QWidget* parent = nullptr);

    void shutdown() const;

    void showWindow();
    void showSettingsTab();
    void showAccountsTab();
    void showNetworkStatusTab();

    /// Pushes the current settings and tailnet state into the adapters, so the QML bindings pick
    /// up whatever changed while the window was hidden.
    void syncSettingsToUi();

    /// Reads the adapters back into TailSettings and applies them, as syncSettingsFromUi() did for
    /// the widget UI. Called when the window is closed.
    void syncSettingsFromUi();

    /// Asks MainWindow to restart the incoming file receiver, as the widget did right after a
    /// save-path change.
    void startListeningForIncomingFiles();

    /// Asks MainWindow to open the advertise routes dialog.
    void showAdvertiseRoutesDialog();

    /// Asks MainWindow to open the DNS settings dialog.
    void showDnsSettingsDialog();

    void userLoggedOut() { changeToState(TailState::NotLoggedIn); }

    void refreshThemebasedItems();

    /// The QQuickWidget hosting the scene. main.cpp's GL backend verifier needs it to find (and
    /// watch for) the quick window inside.
    QQuickWidget* quickWidgetPtr() const { return quickWidget; }

    /// Tears down the current QQuickWidget and builds a fresh one on top of it. Used when the
    /// startup GL probe turns out to have picked the wrong scene graph backend: QRhi backends can
    /// only be switched before the first QQuickWindow is created, so a quick window that came up
    /// on the wrong backend has to be replaced rather than reconfigured. The adapters and their
    /// QML context properties are rebuilt with it, so any state the pages hold is re-pushed by
    /// syncSettingsToUi() on the next show.
    void recreateQuickWidget();

private:
    QQuickWidget* quickWidget = nullptr;
    ThemeManager themeManager;

    /// The adapters, all owned by this window and registered as QML context properties.
    std::unique_ptr<QmlAppAdapter> appAdapter;
    std::unique_ptr<QmlSettingsAdapter> settingsAdapter;
    std::unique_ptr<QmlAccountAdapter> accountAdapter;
    std::unique_ptr<QmlDeviceAdapter> deviceAdapter;
    std::unique_ptr<QmlNetworkStatusAdapter> networkStatusAdapter;
    std::unique_ptr<QmlThemeAdapter> themeAdapter;
    std::unique_ptr<QmlTabController> tabController;
#if defined(DAVFS_ENABLED)
    std::unique_ptr<QmlTailDriveAdapter> tailDriveAdapter;
#endif

    std::unique_ptr<TrayMenuManager> pTrayManager;
    std::unique_ptr<TailRunner> pCurrentExecution;
    std::unique_ptr<PleaseWaitDlg> pLoginInProgressDlg;
    TailStatus pTailStatus{};
    TailDnsStatus pDnsStatus{};
    std::unique_ptr<TailFileReceiver> pFileReceiver;
    std::unique_ptr<NetworkStateMonitor> pNetworkStateMonitor;
    std::unique_ptr<IpnWatcher> pIpnWatcher;

    std::unique_ptr<NotificationsManager> pNotificationsManager;
    std::unique_ptr<ScriptManager> pScriptManager;

    TailState eCurrentState;
    TailSettings settings;
    QList<TailAccountInfo> accounts;

    QMap<QString, QDateTime> seenWarningsAndErrors;

    bool isFixingOperator;

public slots:
    void settingsClosed();

private slots:
    void tailscaleIsInstalled(bool installed);
    void settingsReadyToRead();
    void dnsStatusUpdated(const TailDnsStatus& dnsStatus);
    void onAccountsListed(const QList<TailAccountInfo>& foundAccounts);
    void onCommandError(const QString& error, bool isSudoRequired);
    void loginFlowStarting(const QString& loginUrl);
    void loginFlowCompleted(bool success = true);
    void onIpnEvent(const IpnEventData& eventData);
    void ipAddressCopiedToClipboard(const QString& ipAddress, const QString& hostname) const;
    void onNewPeerDiscovered(const TailDeviceInfo& peer) const;
    void onPeerRemoved(const TailDeviceInfo& peer) const;

#if defined(DAVFS_ENABLED)
    void drivesListed(const QList<TailDriveInfo>& drives, bool error, const QString& errorMsg);
#endif

    // Send file
    void fileSentToDevice(bool success, const QString& errorMsg, void* userData) const;
    void onTailnetFileReceived(const QString &filePath) const;

    // Network reports
    void netCheckCompleted(bool success, const QMap<QString, QString>& results, QList<QPair<QString, float>>& latencies) const;

    // Advertise routes and other network settings

    // Warnings, Errors etc reporting (Toast messages)
    void showWarningMessage(const QString& title, const QString& message, bool timeLimited = true);
    void showErrorMessage(const QString& title, const QString& message, bool timeLimited = true);

    void onScriptManagerScriptsChanged() const;

private:
    /// Builds the QQuickWidget, registers the adapters as context properties and loads the scene.
    void setupQuickWidget();

    /// Applies a dark or light application palette to match the resolved theme. The QML pages
    /// colour themselves from Theme.qml, but anything palette-driven — the Basic style's attached
    /// ToolTip, the widget-based dialogs — reads qApp->palette(), so it has to follow too.
    void applyThemePalette();

    /// Mirrors the themed palette onto the QQuickWidget's internal quick window, whose attached
    /// ToolTip popups read instead of qApp->palette(). QQuickPalette's roles are set through the
    /// meta-object because its private headers are not installed.
    void applyQuickPalette(const QPalette& palette);

    /// Switches to the new state and returns the prev (old) state back to caller
    TailState changeToState(TailState newState);
    void onTailStatusChanged(const TailStatus& pNewStatus);

    static bool shallowCheckForNetworkAvailable();

protected:
    void showEvent(QShowEvent* event) override;
    void hideEvent(QHideEvent* event) override;
    bool event(QEvent* event) override;
};

#endif // MAINWINDOW_H
