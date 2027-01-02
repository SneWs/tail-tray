#include "MainWindow.h"
#include "Version.h"

#include <QFile>

#include "Paths.h"

#include <QByteArray>
#include <QApplication>
#include <QCoreApplication>
#include <QGuiApplication>
#include <QStyleHints>
#include <QDesktopServices>
#include <QDir>
#include <QFileDialog>
#include <QList>
#include <QMessageBox>
#include <QSettings>
#include <QShowEvent>
#include <QClipboard>
#include <QPalette>
#include <memory>

#include "AdvertiseRoutesDlg.h"
#include "DnsSettingsDlg.h"
#include "KnownValues.h"

#include "ThemeManager.h"

#include <QQmlContext>
#include <QQmlError>
#include <QQuickWidget>

#include <QQuickWindow>
#include <QSGRendererInterface>
#include <QMetaObject>
#include <QTimer>
#include <QVBoxLayout>
#include <QWidget>

namespace {
#if defined(WINDOWS_BUILD)
    // Per-user startup. Task Manager disables an entry by writing StartupApproved
    // and leaving the Run value in place, so both keys have to agree.
    const QString windowsRunKey = QStringLiteral(
        "HKEY_CURRENT_USER\\Software\\Microsoft\\Windows\\CurrentVersion\\Run");
    const QString windowsStartupApprovedKey = QStringLiteral(
        "HKEY_CURRENT_USER\\Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\StartupApproved\\Run");
    const QString windowsStartupName = QStringLiteral("Tail Tray");

    [[nodiscard]] bool isWindowsStartupEntryEnabled() {
        QSettings runKey(windowsRunKey, QSettings::NativeFormat);
        if (runKey.status() != QSettings::NoError)
            return false;

        if (runKey.value(windowsStartupName).toString().isEmpty())
            return false;

        QSettings approved(windowsStartupApprovedKey, QSettings::NativeFormat);
        const auto state = approved.value(windowsStartupName).toByteArray();
        if (state.isEmpty())
            return true;

        // The low bit is the disabled flag. 0x02 is enabled, 0x03 is disabled.
        const auto flag = static_cast<unsigned char>(state.at(0));
        return (flag & 0x01) == 0;
    }

    void setWindowsStartupEntryEnabled(bool enabled) {
        QSettings runKey(windowsRunKey, QSettings::NativeFormat);
        QSettings approved(windowsStartupApprovedKey, QSettings::NativeFormat);

        if (enabled) {
            const auto exePath = QDir::toNativeSeparators(
                QCoreApplication::applicationFilePath());
            // --background is the autostart flag: if tail-tray is already
            // running, this launch must not raise the window.
            runKey.setValue(
                windowsStartupName,
                QString("\"%1\" --background").arg(exePath));

            // 12-byte blob Task Manager writes for an enabled startup entry.
            QByteArray enabledState(12, '\0');
            enabledState[0] = static_cast<char>(0x02);
            approved.setValue(windowsStartupName, enabledState);
        } else {
            runKey.remove(windowsStartupName);
            approved.remove(windowsStartupName);
        }

        runKey.sync();
        approved.sync();

        if (runKey.status() != QSettings::NoError ||
            approved.status() != QSettings::NoError) {
            qDebug() << "Failed to update the Windows start on login entry";
        }
    }
#endif
}

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , pTrayManager(nullptr)
    , pCurrentExecution(nullptr)
    , pLoginInProgressDlg(nullptr)
    , pFileReceiver(nullptr)
    , pNetworkStateMonitor(std::make_unique<NetworkStateMonitor>(this))
    , pIpnWatcher(std::make_unique<IpnWatcher>(this))
    , eCurrentState(TailState::NoAccount), settings(this)
    , isFixingOperator(false) {

    pCurrentExecution = std::make_unique<TailRunner>(settings, this);
    pScriptManager = std::make_unique<ScriptManager>(settings, this);
    pTrayManager = std::make_unique<TrayMenuManager>(settings, pCurrentExecution.get(), themeManager, pScriptManager.get(), this);
    pNotificationsManager = std::make_unique<NotificationsManager>(pTrayManager.get(), this);

    // Set the application palette before the QQuickWidget is built, so its quick window (and any
    // popup/tooltip windows it creates later) start life with the themed palette rather than the
    // stock-light one. applyThemePalette() also runs again on every theme change.
    applyThemePalette();

    setupQuickWidget();

#if defined(DAVFS_ENABLED)
    connect(pCurrentExecution.get(), &TailRunner::driveListed, this,
            &MainWindow::drivesListed);
#endif

    connect(pCurrentExecution.get(), &TailRunner::tailscaleIsInstalled, this,
            &MainWindow::tailscaleIsInstalled);
    connect(pCurrentExecution.get(), &TailRunner::settingsRead, this,
            &MainWindow::settingsReadyToRead);
    connect(pCurrentExecution.get(), &TailRunner::dnsStatusRead, this,
            &MainWindow::dnsStatusUpdated);
    connect(pCurrentExecution.get(), &TailRunner::accountsListed, this,
            &MainWindow::onAccountsListed);
    connect(pCurrentExecution.get(), &TailRunner::commandError, this,
            &MainWindow::onCommandError);
    connect(pCurrentExecution.get(), &TailRunner::statusUpdated, this,
            &MainWindow::onTailStatusChanged);
    connect(pCurrentExecution.get(), &TailRunner::loginFlowStarting, this,
            &MainWindow::loginFlowStarting);
    connect(pCurrentExecution.get(), &TailRunner::loginFlowCompleted, this,
            &MainWindow::loginFlowCompleted);
    connect(pCurrentExecution.get(), &TailRunner::fileSent, this,
            &MainWindow::fileSentToDevice);
    connect(pCurrentExecution.get(), &TailRunner::newPeerDiscovered, this,
            &MainWindow::onNewPeerDiscovered);
    connect(pCurrentExecution.get(), &TailRunner::peerRemoved, this,
            &MainWindow::onPeerRemoved);

    connect(pNetworkStateMonitor.get(), &NetworkStateMonitor::netCheckCompleted,
            this, &MainWindow::netCheckCompleted);
    connect(pIpnWatcher.get(), &IpnWatcher::eventReceived, this,
            &MainWindow::onIpnEvent);

    connect(pTrayManager.get(), &TrayMenuManager::ipAddressCopiedToClipboard,
            this, &MainWindow::ipAddressCopiedToClipboard);

    connect(deviceAdapter.get(), &QmlDeviceAdapter::ipAddressCopiedToClipboard,
            this, &MainWindow::ipAddressCopiedToClipboard);

    changeToState(TailState::NotLoggedIn);

    // NOTE! We first check and validate that the tailscale binary / service /
    // daemon is installed if we get a positive outcome from that, we will
    // bootstrap the rest of the flow.
    pCurrentExecution->checkIfInstalled();

    connect(tabController.get(), &QmlTabController::closeRequested, this,
            &MainWindow::settingsClosed);

    // Make sure the settings tab is selected by default
    tabController->setCurrentTab("settings");

#if defined(DAVFS_ENABLED)
    // The Tail Drive tab is only reachable when it has been enabled, as the old
    // insertTab() logic did. The adapter itself follows the daemon state below.
    if (settings.tailDriveEnabled()) {
        tailDriveAdapter->stateChangedTo(pTailStatus);
    }
#endif

    // Script manager hooks
    connect(pScriptManager.get(), &ScriptManager::availableScriptsChanged, this,
            &MainWindow::onScriptManagerScriptsChanged);

    // Theme override: the UI settings page writes through QmlSettingsAdapter and then asks for
    // a refresh here, as the combo handler did. Only fires on actual theme changes — the plain
    // `changed` signal is emitted after every setting write and must not re-enter syncSettingsToUi.
    connect(settingsAdapter.get(), &QmlSettingsAdapter::themeOverrideChanged, this, [this]() {
        const auto theme = settings.preferedTheme();
        qDebug() << "Theme override selected: " << theme;
        themeManager.setOverride(theme);
        changeToState(eCurrentState);
        syncSettingsToUi();
        applyThemePalette();
    });

#if QT_VERSION >= QT_VERSION_CHECK(6, 5, 0)
    // Qt 6.5+ emits colorSchemeChanged when the platform's light/dark preference flips
    // (e.g. KDE theme switch, GNOME colour-scheme change). This is the most reliable signal
    // for detecting a platform theme change; the QEvent::StyleChange / ApplicationPaletteChange
    // handlers in event() are fallbacks for older Qt.
    connect(QGuiApplication::styleHints(), &QStyleHints::colorSchemeChanged, this,
            [this](Qt::ColorScheme) { refreshThemebasedItems(); });
#endif

    const auto preferedTheme = settings.preferedTheme();
    if (preferedTheme.length() > 1) {
        // We have a override
        themeManager.setOverride(preferedTheme);
    }

    // Match the application palette (tooltips, dialogs) to the resolved theme from the start.
    applyThemePalette();

    pScriptManager->tryInstallWatcher();
}

void MainWindow::setupQuickWidget() {
    appAdapter = std::make_unique<QmlAppAdapter>(this);
    settingsAdapter = std::make_unique<QmlSettingsAdapter>(settings, this);
    accountAdapter = std::make_unique<QmlAccountAdapter>(pCurrentExecution.get(), settings, this);
    deviceAdapter = std::make_unique<QmlDeviceAdapter>(pCurrentExecution.get(), this);
    networkStatusAdapter = std::make_unique<QmlNetworkStatusAdapter>(this);
    themeAdapter = std::make_unique<QmlThemeAdapter>(themeManager, this);
    tabController = std::make_unique<QmlTabController>(this);
#if defined(DAVFS_ENABLED)
    tailDriveAdapter = std::make_unique<QmlTailDriveAdapter>(pCurrentExecution.get(), this);
#endif

    quickWidget = new QQuickWidget(this);

    auto* context = quickWidget->rootContext();
    context->setContextProperty("appAdapter", appAdapter.get());
    context->setContextProperty("settingsAdapter", settingsAdapter.get());
    context->setContextProperty("accountAdapter", accountAdapter.get());
    context->setContextProperty("deviceAdapter", deviceAdapter.get());
    context->setContextProperty("networkStatusAdapter", networkStatusAdapter.get());
    context->setContextProperty("themeAdapter", themeAdapter.get());
    context->setContextProperty("tabController", tabController.get());
#if defined(DAVFS_ENABLED)
    context->setContextProperty("tailDriveAdapter", tailDriveAdapter.get());
#endif

    quickWidget->setResizeMode(QQuickWidget::SizeRootObjectToView);

    auto* central = new QWidget(this);
    auto* layout = new QVBoxLayout(central);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->addWidget(quickWidget);
    setCentralWidget(central);

    // The old MainWindow.ui carried this geometry; the QML window has no .ui of its own, so it
    // lands here. The minimum keeps the tab bar and the account list usable when narrowed.
    setMinimumSize(588, 480);
    resize(780, 640);

    quickWidget->setSource(QUrl("qrc:/qml/MainWindow.qml"));

    // QQuickWidget creates its internal quick window lazily (on first polish/show), so the palette
    // push in applyThemePalette() is a no-op at this point. Re-apply once the window exists —
    // statusChanged(Ready) fires after that, and a single-shot timer covers the case where it has
    // already fired during setSource().
    connect(quickWidget, &QQuickWidget::statusChanged, this, [this](QQuickWidget::Status status) {
        if (status == QQuickWidget::Ready) {
            applyThemePalette();
        } else if (status == QQuickWidget::Error) {
            // A blank window with no crash usually means the scene failed to load — a missing QML
            // module or a broken binding. Log every error so the cause shows up in the log rather
            // than leaving an unexplained white rectangle.
            for (const QQmlError& error : quickWidget->errors()) {
                qWarning() << "QQuickWidget load error:" << error.toString();
            }
        }
    });

    // Surface scene graph failures (e.g. the D3D11 swapchain trouble on some Windows machines)
    // instead of letting them present a blank window silently.
    connect(quickWidget, &QQuickWidget::sceneGraphError, this,
            [](QQuickWindow::SceneGraphError error, const QString& message) {
                qWarning() << "QQuickWidget scene graph error" << error << ":" << message;
            });

    // One-shot render diagnostic: after the first rendered frame, report which backend is active,
    // whether the scene actually loaded, and whether the framebuffer has any non-background pixels.
    // A white window with a healthy log points at rendering; an empty log or a uniform framebuffer
    // points at the scene never drawing. Runs once, on the first afterRendering of the quick window.
    if (QQuickWindow* quickWindow = quickWidget->quickWindow()) {
        connect(quickWindow, &QQuickWindow::afterRendering, quickWindow, [this]() {
            static bool reported = false;

            if (reported)
                return;

            reported = true;

            const bool sceneLoaded = quickWidget->rootObject() != nullptr;
            const QString api = QQuickWindow::graphicsApi() == QSGRendererInterface::Software
                ? QStringLiteral("software")
                : QStringLiteral("hardware");

            qInfo() << "QQuickWidget first render: backend=" << api
                    << "sceneLoaded=" << sceneLoaded
                    << "size=" << quickWidget->size();

            if (!sceneLoaded) {
                for (const QQmlError& error : quickWidget->errors()) {
                    qWarning() << "  load error:" << error.toString();
                }
            }
        });
    }

    QTimer::singleShot(0, this, [this]() {
        applyThemePalette();
    });
}

void MainWindow::shutdown() const {
    if (pIpnWatcher != nullptr)
        pIpnWatcher->stop();

    if (pNetworkStateMonitor != nullptr)
        pNetworkStateMonitor->shutdown();

    if (pFileReceiver != nullptr)
        pFileReceiver->shutdown();

    if (pCurrentExecution != nullptr)
        pCurrentExecution->shutdown();
}

// Not showNormal(): on a visible window it asks to un-maximize, and compositors that treat
// that request as a toggle (Hyprland) maximize the window instead.
void MainWindow::showWindow() {
    setWindowState(windowState() & ~Qt::WindowMinimized);
    show();
}

void MainWindow::recreateQuickWidget() {
    // Drop the old widget (and with it its quick window and scene graph) before building the new
    // one, so the fresh QQuickWindow is created under the scene graph backend QT_QUICK_BACKEND was
    // just set to. The adapters are rebuilt from scratch — they hold no state of their own beyond
    // what TailSettings and the adapters' constructors re-read — and setupQuickWidget() re-registers
    // them as context properties on the new root context.
    quickWidget->deleteLater();

    setupQuickWidget();
}

void MainWindow::showSettingsTab() {
    tabController->setCurrentTab("settings");
    showWindow();
}

void MainWindow::showAccountsTab() {
    tabController->setCurrentTab("account");
    showWindow();
}

void MainWindow::showNetworkStatusTab() {
    tabController->setCurrentTab("networkStatus");
    showWindow();
}

void MainWindow::tailscaleIsInstalled(bool installed) {
    if (!installed) {
        qDebug() << "WARNING! Tailscale isn't installed. We will not be able to "
                    "continue running Tail Tray!";
        qDebug()
            << "You can download and install tailscale from https://tailscale.com";

        changeToState(TailState::NotLoggedIn);
        showNormal();

        QMessageBox::warning(
            this, tr("Error"),
            tr("It does not look like you have installed Tailscale on this "
               "machine.\nOr tailscale isn't in your PATH.\n\nYou can download and "
               "install tailscale from https://tailscale.com"));

        close();
        // Since we are getting the signal from within a process, delay the exit a
        // bit to allow the invoking process to complete before exiting the
        // application
        QTimer::singleShot(500, [this]() { QApplication::exit(-1); });
        return;
    }

    qDebug() << "Tailscale seems to be installed, let's bootstrap and run!";

    // NOTE: The bootstrap to get this started is as follows:
    // 1. Read settings from Tailscale daemon
    // 2. Once that is successfully read, it will internally call getAccounts()
    // 3. Once getAccounts() have returned it will once again internally call
    // getStatus()
    // 4. Once getStatus() returns we are in a running state, eg logged in and
    // connected OR logged out OR logged in and disconnected etc...
    pCurrentExecution->bootstrap();
    pIpnWatcher->start();
}

void MainWindow::settingsReadyToRead() {
    auto tailscalePrefs = pCurrentExecution->currentSettings();

    // qDebug() << "Settings recv from Tailscale:";
    // qDebug() << "Operator: " << tailscalePrefs->operatorUser;
    // qDebug() << "Hostname: " << tailscalePrefs->hostname;
    // qDebug() << "Logged out: " << tailscalePrefs->loggedOut;
    // qDebug() << "Net filer kind: " << tailscalePrefs->netfilterKind;
    // qDebug() << "Net filer mode: " << tailscalePrefs->netfilterMode;
    // qDebug() << "Posture checking: " << tailscalePrefs->postureChecking;
    // qDebug() << "Route all: " << tailscalePrefs->routeAll;
    // qDebug() << "Shields up: " << tailscalePrefs->shieldsUp;
    // qDebug() << "Want running: " << tailscalePrefs->wantRunning;
    // qDebug() << "Allow single hosts: " << tailscalePrefs->allowSingleHosts;
    // qDebug() << "No stateful filtering: " <<
    // tailscalePrefs->noStatefulFiltering; qDebug() << "Run web client: " <<
    // tailscalePrefs->runWebClient; qDebug() << "Control panel URL: " <<
    // tailscalePrefs->controlURL; qDebug() << "Corporate DNS: " <<
    // tailscalePrefs->corpDNS; qDebug() << "Internal exit node prior: " <<
    // tailscalePrefs->internalExitNodePrior; qDebug() << "Run SSH: " <<
    // tailscalePrefs->runSSH; qDebug() << "No SNAT: " << tailscalePrefs->noSNAT;
    // qDebug() << "Allow Exit node LAN Access: " <<
    // tailscalePrefs->exitNodeAllowLANAccess;
    auto isExitNode = tailscalePrefs.isExitNode();

#if defined(WINDOWS_BUILD)
    // qDebug() << "Notepad URLs: " << tailscalePrefs->notepadURLs;
#endif

    // Sync settings with local settings
    settings.allowIncomingConnections(!tailscalePrefs.shieldsUp);
    settings.useTailscaleDns(tailscalePrefs.corpDNS);
    settings.exitNodeAllowLanAccess(tailscalePrefs.exitNodeAllowLANAccess);
    settings.advertiseAsExitNode(isExitNode);
    settings.autoUpdateTailscale(tailscalePrefs.autoUpdate_Apply);

    syncSettingsToUi();

    if (isFixingOperator)
        return;

    // Make sure current user is operator
    auto isUserOperator =
        tailscalePrefs.operatorUser == qEnvironmentVariable("USER");
    if (!isUserOperator && !tailscalePrefs.loggedOut) {
        isFixingOperator = true;

        const auto response = QMessageBox::warning(
            nullptr, "Failed to run command",
            "To be able to control tailscale you need to be root or set yourself "
            "as operator. Do you want to set yourself as operator?",
            QMessageBox::Ok | QMessageBox::Cancel, QMessageBox::Ok);

        if (response == QMessageBox::Ok) {
            pCurrentExecution->setOperator();
        }

        isFixingOperator = false;
    } else {
        isFixingOperator = false;

        // Operator confirmed, lets continue the flow
        pCurrentExecution->getAccounts();
    }
}

void MainWindow::dnsStatusUpdated(const TailDnsStatus &dnsStatus) {
    pDnsStatus = dnsStatus;

    // qDebug() << "DNS Status recv from Tailscale:";
    //
    // qDebug() << "Split DNS routes:";
    // for (const auto& r : dnsStatus->splitDnsRoutes)
    //     qDebug() << "\t" << r.first << ": " << r.second;
    //
    // qDebug() << "Search Domains";
    // for (const auto& d : dnsStatus->searchDomains)
    //     qDebug() << "\t" << d;
}

void MainWindow::onAccountsListed(const QList<TailAccountInfo> &foundAccounts) {
    accounts = foundAccounts;
    pTrayManager->onAccountsListed(foundAccounts);
    pTrayManager->stateChangedTo(eCurrentState, pTailStatus);

    accountAdapter->onAccountsListed(foundAccounts);
    accountAdapter->onTailStatusChanged(pTailStatus);
}

void MainWindow::onCommandError(const QString &error, bool isSudoRequired) {
    if (isSudoRequired) {
        if (isFixingOperator)
            return;

        isFixingOperator = true;

        const auto &prefs = pCurrentExecution->currentSettings();
        if (prefs.loggedOut) {
            return;
        }

        const auto response = QMessageBox::warning(
            this, tr("Sudo required"),
            error + tr("\n\nTo use Tail Tray you need to be set as operator. Do "
                       "you want to set yourself as operator now?"),
            QMessageBox::Ok | QMessageBox::Cancel);

        if (response == QMessageBox::Ok)
            pCurrentExecution->setOperator();

        return;
    }

    QMessageBox::warning(this, tr("Error running tailscale"), error);
}

void MainWindow::settingsClosed() {
    syncSettingsFromUi();

    if (eCurrentState == TailState::Connected)
        pCurrentExecution->start();

    hide();

    pScriptManager->tryInstallWatcher();
}

void MainWindow::loginFlowStarting(const QString &loginUrl) {
    qDebug() << "Login flow starting... Will send user to"
             << (loginUrl.isEmpty() ? "Waiting for URL..." : loginUrl);

    if (!loginUrl.isEmpty()) {
        QDesktopServices::openUrl(QUrl(loginUrl));
    }

    // Show main window - accounts tab
    showAccountsTab();

    // And create and show dialog for login flow...
    if (pLoginInProgressDlg == nullptr) {
        pLoginInProgressDlg = std::make_unique<PleaseWaitDlg>(
            tr("Please wait, login flow is running..."));
        pLoginInProgressDlg->setModal(true);
        pLoginInProgressDlg->setFixedSize(300, 200);
        connect(pLoginInProgressDlg.get(), &PleaseWaitDlg::userCancelled, this,
                [this]() {
                    qDebug() << "User cancelling Login flow...";

                    pCurrentExecution->cancelLoginFlow();
                    loginFlowCompleted(false);
                });
    }

    pLoginInProgressDlg->show();
}

void MainWindow::loginFlowCompleted(bool success) {
    qDebug() << "Login flow completed with"
             << (success ? "Success" : "Failure/Cancelled");

    pLoginInProgressDlg.reset();

    if (success) {
        // Stay on the current tab: the login flow opened the Account tab, where the new account shows up
        show();

        pCurrentExecution->start();
    } else {
        // Failure
        QMessageBox::warning(this, tr("Login failure"),
                             tr("Login failed. Please try again"), QMessageBox::Ok,
                             QMessageBox::Ok);
    }
}

void MainWindow::onIpnEvent(const IpnEventData& eventData) {
    // Any non-empty ErrMessage from the IPN stream is always an error.
    if (!eventData.ErrMessage.isEmpty()) {
        showErrorMessage(tr("Tailscale Error"), eventData.ErrMessage);
    }

    // Map well-known IPN states to an appropriate notification
    if (!eventData.State.isEmpty()) {
        if (eventData.State == "Starting") {
            pNotificationsManager->showLevelNotification(
                NotificationLevel::Info,
                tr("Tailscale"), tr("Tailscale is starting…"));
        } else if (eventData.State == "Stopped") {
            pNotificationsManager->showLevelNotification(
                NotificationLevel::Info,
                tr("Tailscale"), tr("Tailscale has stopped."));
        } else if (eventData.State == "NeedsLogin") {
            pNotificationsManager->showLevelNotification(
                NotificationLevel::Warning,
                tr("Tailscale"), tr("Tailscale needs you to log in."));
        } else if (eventData.State == "NeedsMachineAuth") {
            pNotificationsManager->showLevelNotification(
                NotificationLevel::Warning,
                tr("Tailscale"), tr("This machine is waiting for authorization."));
        }
    }

    for (const auto& warning : eventData.Health.Warnings.allWarnings) {
        if (warning.Text.isEmpty())
            continue;

        auto level = NotificationLevel::Info;
        if (warning.ImpactsConnectivity) {
            // Connectivity-breaking → highest urgency, regardless of Severity string
            level = NotificationLevel::Critical;
        } else if (warning.Severity == "high") {
            level = NotificationLevel::Error;
        } else if (warning.Severity == "medium" || warning.Severity == "low") {
            level = NotificationLevel::Warning;
        } else if (warning.Severity == "info") {
            level = NotificationLevel::Info;
        }

        // Use de-dup helper for warning/error/critical to avoid spam
        if (level == NotificationLevel::Critical || level == NotificationLevel::Error) {
            showErrorMessage(warning.Title, warning.Text);
        } else if (level == NotificationLevel::Warning) {
            showWarningMessage(warning.Title, warning.Text);
        } else {
            pNotificationsManager->showLevelNotification(level, warning.Title, warning.Text);
        }
    }

    pCurrentExecution->bootstrap();
}

void MainWindow::ipAddressCopiedToClipboard(const QString &ipAddress,
                                            const QString &hostname) const {
    pNotificationsManager->showNotification(
        tr("IP address copied"), "IP Address " + ipAddress + " for " + hostname +
            " have been copied to clipboard!");
}

void MainWindow::onNewPeerDiscovered(const TailDeviceInfo &peer) const {
    pNotificationsManager->showNodeConnectedNotification(
        peer.getShortDnsName(), peer.tailscaleIPs.join(", "), peer.os);
}

void MainWindow::onPeerRemoved(const TailDeviceInfo &peer) const {
    pNotificationsManager->showNodeDisconnectedNotification(
        peer.getShortDnsName(), peer.tailscaleIPs.join(", "), peer.os);
}

#if defined(DAVFS_ENABLED)
void MainWindow::drivesListed(const QList<TailDriveInfo> &drives, bool error,
                              const QString &errorMsg) {
    if (error) {
        pTailStatus.drivesConfigured = false;
        qDebug() << errorMsg;
        qDebug() << "To read more about configuring tail drives, see "
                    "https://tailscale.com/kb/1369/taildrive";

        QMessageBox::information(nullptr, tr("Tail Drive - Error"),
                                 tr("Tail drives needs to be enabled in ACL. "
                                    "Please go to the admin dashboard.\n\n") +
                                      errorMsg,
                                 QMessageBox::Ok);

        tailDriveAdapter->drivesConfiguredChanged(false);

        return; // Nothing more to do here
    }

    pTailStatus.drivesConfigured = true;

    // Store available drives
    pTailStatus.drives = QList(drives);

    // Refresh the tray icon menus
    pTrayManager->stateChangedTo(eCurrentState, pTailStatus);

    // And the UI for it
    tailDriveAdapter->drivesConfiguredChanged(true);
    tailDriveAdapter->stateChangedTo(pTailStatus);
}
#endif

void MainWindow::fileSentToDevice(bool success, const QString &errorMsg,
                                  void *userData) const {
    if (!success) {
        pNotificationsManager->showErrorNotification(tr("Failed to send file"),
                                                     errorMsg);
    }

    if (userData == nullptr) {
        return;
    }

    const auto userDataStr = static_cast<QString *>(userData);
    QFileInfo fileInfo(*userDataStr);
    pNotificationsManager->showFileNotification(
        tr("File sent"), tr("The file %1 has been sent!").arg(*userDataStr),
        fileInfo);

    delete userDataStr;
}

void MainWindow::startListeningForIncomingFiles() {
    if (pFileReceiver != nullptr)
        pFileReceiver.reset();

    pFileReceiver = std::make_unique<TailFileReceiver>(
        settings.tailFilesDefaultSavePath(), this);
    connect(pFileReceiver.get(), &TailFileReceiver::fileReceived, this,
            &MainWindow::onTailnetFileReceived);

    connect(pFileReceiver.get(), &TailFileReceiver::errorListening, this,
            [this](const QString &errorMsg) {
                pNotificationsManager->showErrorNotification(tr("Error"), errorMsg);
            });
}

void MainWindow::onTailnetFileReceived(const QString& filePath) const {
    const QFileInfo file(filePath);
    pNotificationsManager->showFileNotification(tr("File received"),
                                                tr("File %1 has been saved in %2")
                                                    .arg(file.fileName())
                                                    .arg(file.absolutePath()),
                                                file);
}

void MainWindow::netCheckCompleted(
    bool success, const QMap<QString, QString> &results,
    QList<QPair<QString, float>> &latencies) const {
    // The adapter sorts the latencies and annotates "Nearest DERP", as the widget
    // table did.
    networkStatusAdapter->netCheckCompleted(results, latencies);
}

void MainWindow::showAdvertiseRoutesDialog() {
    const auto knownRoutes =
        pCurrentExecution->currentSettings().getFilteredAdvertiseRoutes();

    AdvertiseRoutesDlg dlg(knownRoutes);
    dlg.setWindowIcon(windowIcon());
    const auto result = dlg.exec();
    if (result != QDialog::Accepted)
        return;

    const auto &routes = dlg.getDefinedRoutes();
    pCurrentExecution->advertiseRoutes(routes);

    syncSettingsToUi();
}

void MainWindow::showDnsSettingsDialog() {
    DnsSettingsDlg dlg(pDnsStatus, settings.useTailscaleDns());
    dlg.setWindowIcon(windowIcon());
    dlg.exec();

    settings.useTailscaleDns(dlg.isTailscaleDnsEnabled());
    syncSettingsToUi();
}

void MainWindow::showWarningMessage(const QString &title,
                                    const QString &message, bool timeLimited) {
    auto key = message.toLower().trimmed();
    if (timeLimited) {
        auto now = QDateTime::currentDateTime();
        if (seenWarningsAndErrors.contains(key)) {
            auto lastShown = seenWarningsAndErrors[message];
            auto diff = lastShown.secsTo(now);
            if (diff < 60 * 60) // 1 hour
                return;           // No point in showing the same message again
        } else {
            seenWarningsAndErrors.insert(key, now);
        }
    }

    pNotificationsManager->showWarningNotification(title, message);
}

void MainWindow::showErrorMessage(const QString &title, const QString &message,
                                  bool timeLimited) {
    auto key = message.toLower().trimmed();
    if (timeLimited) {
        auto now = QDateTime::currentDateTime();
        if (seenWarningsAndErrors.contains(key)) {
            auto lastShown = seenWarningsAndErrors[message];
            auto diff = lastShown.secsTo(now);
            if (diff < 60 * 60) // 1 hour
                return;           // No point in showing the same message again
        } else {
            seenWarningsAndErrors.insert(key, now);
        }
    }

    pNotificationsManager->showErrorNotification(title, message);
}

void MainWindow::onScriptManagerScriptsChanged() const {
    // Trigger re-load of menus
    pTrayManager->stateChangedTo(eCurrentState, pTailStatus);
}

void MainWindow::showEvent(QShowEvent *event) {
    QMainWindow::showEvent(event);

    // Read settings, and it will be synced to UI once read
    pCurrentExecution->readSettings();
    pTrayManager->windowVisibilityChanged(isVisible());
}

void MainWindow::hideEvent(QHideEvent *event) {
    QMainWindow::hideEvent(event);

    // A minimize also sends a hide event but leaves isVisible() true, as the tray item expects
    pTrayManager->windowVisibilityChanged(isVisible());
}

void MainWindow::refreshThemebasedItems() {
    // Refresh UI & tray state
    changeToState(eCurrentState);
    syncSettingsToUi();

    // A style change means the platform theme may have switched (desktop theme change while
    // "Follow System" is active). Invalidate the cached detection and let the adapters emit.
    themeManager.refreshPlatformTheme();

    applyThemePalette();

    themeAdapter->refresh();
}

void MainWindow::applyThemePalette() {
    // The QML scene colours itself from Theme.qml, but the Basic style's attached ToolTip and
    // the widget-based dialogs read qApp->palette(). Mirror the Theme.qml palette into the app
    // palette so those follow the theme instead of staying stock-light in dark mode. The values
    // match Theme.qml so a tooltip and the card behind it agree on every colour.
    const bool dark = themeManager.isDarkMode();

    // Start from the current palette so platform-specific roles we do not override (Mid, Dark,
    // Light, ...) keep whatever the platform style set, then re-colour the roles that matter.
    // Tooltips are rendered from the palette's INACTIVE colour group (tooltips are not active
    // windows), so every role has to be set on all three groups — Active, Inactive and
    // Disabled — or the tooltip keeps showing the stock colour.
    QPalette palette = qApp->palette();

    const QColor windowBackground(dark ? QStringLiteral("#1b1e24") : QStringLiteral("#eff0f1"));
    const QColor cardBackground(dark ? QStringLiteral("#23262e") : QStringLiteral("#fcfcfc"));
    const QColor textPrimary(dark ? QStringLiteral("#eff0f1") : QStringLiteral("#232629"));
    const QColor accent(dark ? QStringLiteral("#50a1ff") : QStringLiteral("#0e6ad6"));
    const QColor highlightedText(dark ? windowBackground : QStringLiteral("#ffffff"));

    for (QPalette::ColorGroup group : { QPalette::Active, QPalette::Inactive, QPalette::Disabled }) {
        palette.setColor(group, QPalette::Window, windowBackground);
        palette.setColor(group, QPalette::Base, cardBackground);
        palette.setColor(group, QPalette::AlternateBase, windowBackground);
        palette.setColor(group, QPalette::ToolTipBase, cardBackground);
        palette.setColor(group, QPalette::ToolTipText, textPrimary);
        palette.setColor(group, QPalette::WindowText, textPrimary);
        palette.setColor(group, QPalette::Text, textPrimary);
        palette.setColor(group, QPalette::Button, cardBackground);
        palette.setColor(group, QPalette::ButtonText, textPrimary);
        palette.setColor(group, QPalette::BrightText, textPrimary);
        palette.setColor(group, QPalette::Highlight, accent);
        palette.setColor(group, QPalette::HighlightedText, highlightedText);
    }

    qApp->setPalette(palette);

    // QQuickWidget renders through its own internal QQuickWindow, which never inherits the
    // qApp palette — attached ToolTip popups read that window's palette and stayed stock-light.
    // QQuickWindow::palette() is a QML-registered property (a lazily-created QQuickPalette), so
    // its colour roles can be set through the meta-object; no private headers are needed. The
    // window is created lazily by QQuickWidget, so this runs once here and again after the
    // quick widget has been set up. Same for the popup windows: they inherit from their parent
    // quick window, which QQuickWindowPrivate re-syncs on every ApplicationPaletteChange.
    applyQuickPalette(palette);

    if (quickWidget != nullptr) {
        quickWidget->setPalette(palette);
    }

    // Push the palette onto any live popup windows (menus, tooltips) so a theme switch recolours
    // them immediately instead of waiting for the next open.
    for (QWidget* popup : QApplication::topLevelWidgets()) {
        if (popup != this && popup->isWindow()) {
            popup->setPalette(palette);
        }
    }
}

void MainWindow::applyQuickPalette(const QPalette& palette) {
    if (quickWidget == nullptr || quickWidget->quickWindow() == nullptr) {
        return;
    }

    // QQuickWindow::palette() is a private property typed as the opaque QQuickPalette* (a QObject
    // subclass, but only forward-declared here — no private headers installed). Fetch it through
    // the property system and write its colour roles with setProperty — QQuickPalette's setters
    // are not invokable methods, but its properties are writable. In Qt 6.4 the roles live flat
    // on QQuickPalette itself (no colour-group split).
    const QVariant paletteVariant = quickWidget->quickWindow()->property("palette");
    QObject* quickPalette = paletteVariant.value<QObject*>();
    if (quickPalette == nullptr) {
        return;
    }

    const QColor cardBackground(palette.color(QPalette::Base));
    const QColor textPrimary(palette.color(QPalette::Text));

    auto setColor = [&](const char* role, const QColor& color) {
        quickPalette->setProperty(role, QVariant::fromValue(color));
    };

    setColor("toolTipBase", cardBackground);
    setColor("toolTipText", textPrimary);
    setColor("windowText", textPrimary);
    setColor("text", textPrimary);
    setColor("buttonText", textPrimary);
    setColor("base", cardBackground);
    setColor("button", cardBackground);
}

bool MainWindow::event(QEvent* event) {
    // StyleChange: the desktop switched its widget style (e.g. Breeze → Breeze Dark).
    // ApplicationPaletteChange: the desktop switched light/dark without changing the style
    //   (e.g. KDE Plasma's "Light/Dark" toggle, GNOME colour-scheme change). Both mean the
    //   platform theme may have flipped, so refresh the cached detection and re-emit.
    if (event->type() == QEvent::StyleChange
        || event->type() == QEvent::ApplicationPaletteChange) {
        refreshThemebasedItems();
    }

    return QMainWindow::event(event);
}

TailState MainWindow::changeToState(TailState newState) {
    const auto retVal = eCurrentState;
    const auto didChangeState = eCurrentState != newState;
    eCurrentState = newState;

    if (eCurrentState == TailState::NotLoggedIn) {
        // Clear the status
        pTailStatus = TailStatus{};
        pTailStatus.user = TailUser{};
    }

    if (newState == TailState::Connected) {
        setWindowIcon(themeManager.getConnectedTrayIcon());
    }
    else {
        setWindowIcon(themeManager.getDisconnectedTrayIcon());
    }

    if (didChangeState) {
        // If we're not connected, don't allow showing/changing tabs etc. The Account tab is
        // always enabled; the rest follows `connected`, which QML binds to.
        appAdapter->setConnected(newState == TailState::Connected);

        seenWarningsAndErrors.clear();
    }

    pTrayManager->stateChangedTo(newState, pTailStatus);
    accountAdapter->onTailStatusChanged(pTailStatus);

    if (eCurrentState == TailState::NotConnected ||
        eCurrentState == TailState::NotLoggedIn) {
        // Nothing more to do
        return retVal;
    }

    const auto isOnline = eCurrentState == TailState::Connected;
    if (isOnline && retVal != TailState::Connected) {
        startListeningForIncomingFiles();

#if defined(DAVFS_ENABLED)
        tailDriveAdapter->stateChangedTo(pTailStatus);
        if (settings.tailDriveEnabled()) {
            pCurrentExecution->listDrives();
        }
#endif
    }

    return retVal;
}

void MainWindow::onTailStatusChanged(const TailStatus &pNewStatus) {
    // NOTE: Make sure to capture any stored drive data from prev drive listing
    //       if not we will lose track of the drives
    QList<TailDriveInfo> drives = pTailStatus.drives;
    pTailStatus = pNewStatus;
    pTailStatus.drives = drives;

    const auto &tailscalePrefs = pCurrentExecution->currentSettings();

    if (pTailStatus.user.id > 0) {
        if (pTailStatus.self.online)
            changeToState(TailState::Connected);
        else
            changeToState(TailState::NotConnected);

        if (pTailStatus.health.count() > 0) {
            auto now = QDateTime::currentDateTime();
            QString str{};
            for (const auto &s : pTailStatus.health)
                str += s + "\n";

            if (str.length() > 1)
                showWarningMessage(tr("Warning"), str);
        }

        auto formattedVersion =
            pTailStatus.version.mid(0, pTailStatus.version.indexOf("-"));

        // The About page shows the version without the build suffix, as the widget did.
        appAdapter->setTailscaleVersion("Tailscale " + tr("Version ") +
                                        formattedVersion);
    } else {
        changeToState(TailState::NotLoggedIn);
    }

    accountAdapter->onTailStatusChanged(pTailStatus);

    if (eCurrentState == TailState::Connected)
        deviceAdapter->syncToUi(pTailStatus);

#if defined(DAVFS_ENABLED)
    tailDriveAdapter->stateChangedTo(pTailStatus);
#endif
}

bool MainWindow::shallowCheckForNetworkAvailable() {
    auto *inst = QNetworkInformation::instance();
    if (inst->reachability() == QNetworkInformation::Reachability::Online)
        return true;

    return false;
}

void MainWindow::syncSettingsToUi() {
    // The adapters read straight from TailSettings, so emitting changed() is what makes the QML
    // bindings re-read. Everything else here used to push widget state by hand.

#if defined(WINDOWS_BUILD)
    // The Run key is what actually starts the app at login
    settings.startOnLogin(isWindowsStartupEntryEnabled());
#else
    // Do we have a startup entry?
    auto configDir = QDir::home();
    if (!configDir.cd(".config"))
        return; // That's odd, no .config folder...

    if (!configDir.exists("autostart")) {
        if (!configDir.mkdir("autostart"))
            return;
    }

    configDir.cd("autostart");
    settings.startOnLogin(
        QFile::exists(configDir.absolutePath() + "/tail-tray.desktop"));
#endif

#if defined(DAVFS_ENABLED)
    if (settings.tailDriveEnabled()) {
        tailDriveAdapter->stateChangedTo(pTailStatus);

        if (eCurrentState == TailState::Connected) {
            pCurrentExecution->listDrives();
        }
    }
#endif

    // Devices only matter while connected, same as the widget UI.
    if (eCurrentState == TailState::Connected)
        deviceAdapter->syncToUi(pTailStatus);

    // Mirror the daemon's advertise routes in, so the settings page can show them.
    const_cast<QmlSettingsAdapter*>(settingsAdapter.get())->setAdvertisedRoutes(
        pCurrentExecution->currentSettings().getFilteredAdvertiseRoutes());

    // Wake the bindings so they re-read everything above.
    emit const_cast<QmlSettingsAdapter*>(settingsAdapter.get())->changed();

    if (eCurrentState == TailState::Connected) {
        // The account details follow the daemon, so refresh them here too.
        accountAdapter->onTailStatusChanged(pTailStatus);
    }
}

void MainWindow::syncSettingsFromUi() {
    // The adapters write straight into TailSettings, so this reads them back and applies the
    // side effects that used to live in the widget handlers.
    settings.allowIncomingConnections(settingsAdapter->allowIncomingConnections());
    settings.useTailscaleDns(settingsAdapter->useTailscaleDns());
    settings.advertiseAsExitNode(settingsAdapter->advertiseAsExitNode());
    settings.exitNodeAllowLanAccess(settingsAdapter->exitNodeAllowLanAccess());
    settings.startOnLogin(settingsAdapter->startOnLogin());
    settings.tailDriveEnabled(settingsAdapter->tailDriveEnabled());
    settings.tailDriveMountPath(
        settingsAdapter->tailDriveMountPath().trimmed());
    settings.acceptRoutes(settingsAdapter->acceptRoutes());

#if defined(WINDOWS_BUILD)
    settings.autoUpdateTailscale(settingsAdapter->autoUpdateTailscale());
#endif

    const QDir dir(settingsAdapter->tailFilesDefaultSavePath().trimmed());
    if (dir.exists()) {
        settings.tailFilesDefaultSavePath(
            settingsAdapter->tailFilesDefaultSavePath().trimmed());
        startListeningForIncomingFiles();
    }

    const QString scriptPath = settingsAdapter->tailScriptFilesSavePath().trimmed();
    if (scriptPath.isEmpty()) {
        settings.tailScriptFilesSavePath("");
    } else {
        const QDir scriptsDir(scriptPath);
        if (scriptsDir.exists()) {
            settings.tailScriptFilesSavePath(scriptPath);
        } else {
            settings.tailScriptFilesSavePath("");

            // The widget UI cleared the field when the path did not exist; push the
            // empty value back so QML agrees.
            settingsAdapter->setTailScriptFilesSavePath("");
        }
    }

#if defined(WINDOWS_BUILD)
    setWindowsStartupEntryEnabled(settings.startOnLogin());
#else
    const auto homeDir = QDir::home();
    const auto targetFile =
        homeDir.absolutePath() + "/.config/autostart/tail-tray.desktop";
    if (settings.startOnLogin()) {
        if (!QFile::exists(targetFile)) {
            (void)homeDir.mkpath(".config/autostart");
            QFile::copy(QString(DATAROOTDIR) +
                            QString("/applications/tail-tray.desktop"),
                        targetFile);
        }
    } else {
        QFile::remove(targetFile);
    }
#endif

#if defined(DAVFS_ENABLED)
    if (settings.tailDriveEnabled()) {
        tailDriveAdapter->stateChangedTo(pTailStatus);

        if (eCurrentState == TailState::Connected) {
            pCurrentExecution->listDrives();
        }
    }
#endif

    settings.save();
}

