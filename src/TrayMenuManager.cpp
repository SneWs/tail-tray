#include "TrayMenuManager.h"
#include "ScriptManager.h"

#include <QClipboard>
#include <QDataStream>
#include <QDesktopServices>
#include <QDir>
#include <QFileDialog>
#include <QIODevice>

#include "KnownValues.h"
#include "MainWindow.h"
#include "ManageDriveWindow.h"

#include <algorithm>
#include <functional>

TrayMenuManager::TrayMenuManager(TailSettings& s, TailRunner* runner, ThemeManager& tm, 
  ScriptManager* scriptManager, QObject* parent)
    : QObject(parent)
    , settings(s)
    , pTailRunner(runner)
    , themeManager(tm)
    , pScriptManager(scriptManager)
    , pSysCommand(std::make_unique<SysCommand>())
    , lastKnownState(TailState::NotLoggedIn)
{
  pTrayMenu = std::make_unique<QMenu>("Tail Tray");
  pAccountsMenu = new QMenu(pTrayMenu.get());

  pSysTray = std::make_unique<QSystemTrayIcon>(this);
  pSysTray->setContextMenu(pTrayMenu.get());
  pSysTray->setToolTip("Tailscale");
  updateTrayIcon(false);
  pSysTray->setVisible(true);

  pQuitAction = std::make_unique<QAction>(tr("Quit"));
  pLoginAction = std::make_unique<QAction>(tr("Login"));
  pLogoutAction = std::make_unique<QAction>(tr("Logout"));
  pShowHideWindow = std::make_unique<QAction>(tr("Show Window"));
  pConnected = std::make_unique<QAction>(tr("Connected"));
  pConnected->setEnabled(false);
  pConnect = std::make_unique<QAction>(tr("Connect"));
  pConnecting = std::make_unique<QAction>(tr("Connecting..."));
  pConnecting->setEnabled(false);
  pDisconnect = std::make_unique<QAction>(tr("Disconnect"));
  pThisDevice = std::make_unique<QAction>(tr("This device"));
  pThisDevice->setMenu(pAccountsMenu);
  pExitNodeNone = std::make_unique<QAction>(tr("None"));
  pExitNodeNone->setCheckable(true);
  pExitNodeNone->setChecked(true);
  pExitNodeNone->setEnabled(false);
  pRefreshLocalDns = std::make_unique<QAction>(tr("Refresh Local DNS"));
  pRestartTailscale = std::make_unique<QAction>(tr("Restart Tailscale"));

  setupWellKnownActions();
  stateChangedTo(TailState::NotLoggedIn, TailStatus{});
}

TrayMenuManager::~TrayMenuManager() {
  if (pSysTray) {
    pSysTray->setContextMenu(nullptr);
  }
  if (pThisDevice) {
    pThisDevice->setMenu(nullptr);
  }
  clearMenusForRebuild();
}

QMenu* TrayMenuManager::acquireSubMenu(const QString& key, const QString& title) {
  auto it = reusableSubMenus.find(key);
  if (it != reusableSubMenus.end()) {
    QMenu* menu = it.value();
    if (menu->title() != title) {
      menu->setTitle(title);
    }
    return menu;
  }

  auto* menu = new QMenu(title, pTrayMenu.get());
  reusableSubMenus.insert(key, menu);
  return menu;
}

void TrayMenuManager::clearMenusForRebuild() {
  for (QMenu* menu : std::as_const(reusableSubMenus)) {
    menu->clear();
  }
  if (pAccountsMenu) {
    pAccountsMenu->clear();
  }
  if (pTrayMenu) {
    pTrayMenu->clear();
  }
}

void TrayMenuManager::updateTrayIcon(bool connected) {
  const bool darkMode = themeManager.isDarkMode();
  if (hasSetTrayIcon && lastIconConnected == connected && lastIconDarkMode == darkMode) {
    return;
  }

  hasSetTrayIcon = true;
  lastIconConnected = connected;
  lastIconDarkMode = darkMode;
  pSysTray->setIcon(connected ? themeManager.getConnectedTrayIcon()
                              : themeManager.getDisconnectedTrayIcon());
}

QByteArray TrayMenuManager::buildMenuSignature(TailState state, const TailStatus& pTailStatus,
                                               const QStringList& currentScripts) const {
  QByteArray sig;
  QDataStream out(&sig, QIODevice::WriteOnly);

  int menuKind = 0;
  if (state == TailState::Connected || state == TailState::LoggedIn) {
    menuKind = 2;
  } else if (state == TailState::NotConnected) {
    menuKind = 1;
  }
  out << menuKind;

  if (menuKind == 0) {
    return sig;
  }

  if (menuKind == 1) {
    const bool connecting =
        pTailStatus.backendState == "Starting" || pTailStatus.backendState == "Running";
    out << connecting;
  }

  out << static_cast<qint64>(pTailStatus.user.id) << pTailStatus.user.loginName;

  out << static_cast<qint32>(accounts.size());
  for (const auto& acc : accounts) {
    out << acc.id << acc.tailnet << acc.account;
  }

  if (menuKind == 1) {
    return sig;
  }

  out << pTailStatus.self.id << currentScripts
      << settings.tailDriveEnabled()
      << settings.advertiseAsExitNode()
      << settings.exitNodeAllowLanAccess()
      << pTailStatus.drivesConfigured;

  out << static_cast<qint32>(pTailStatus.drives.size());
  for (const auto& drive : pTailStatus.drives) {
    out << drive.name << drive.path;
  }

  out << static_cast<qint32>(pTailStatus.peers.size());
  for (const auto& dev : pTailStatus.peers) {
    out << dev.id << dev.dnsName << dev.hostName << dev.online
        << dev.exitNode << dev.exitNodeOption << dev.isMullvadExitNode()
        << dev.tailscaleIPs << dev.location.country << dev.location.city;
  }

  return sig;
}

void TrayMenuManager::windowVisibilityChanged(bool visible) {
  pShowHideWindow->setText(visible ? tr("Hide Window") : tr("Show Window"));
}

void TrayMenuManager::onAccountsListed(
    const QList<TailAccountInfo> &foundAccounts) {
  accounts = foundAccounts;
}

void TrayMenuManager::stateChangedTo(TailState newState, const TailStatus& pTailStatus) {
  lastKnownState = newState;

  const bool isConnected = (newState == TailState::Connected || newState == TailState::LoggedIn);
  updateTrayIcon(isConnected);

  const QStringList currentScripts =
      isConnected ? pScriptManager->getDefinedScripts() : QStringList{};
  const QByteArray signature = buildMenuSignature(newState, pTailStatus, currentScripts);
  if (hasBuiltMenu && signature == lastMenuSignature) {
    return;
  }

  clearMenusForRebuild();
  scripts = currentScripts;
  lastMenuSignature = signature;
  hasBuiltMenu = true;

  switch (newState) {
  case TailState::Connected:
  case TailState::LoggedIn: {
    buildConnectedMenu(pTailStatus);
    break;
  }
  case TailState::NoAccount:
  case TailState::NotLoggedIn: {
    buildNotLoggedInMenu();
    break;
  }
  case TailState::NotConnected: {
    buildNotConnectedMenu(pTailStatus);
    break;
  }
  default:
    assert(!"Unhandled TailState status!");
  }
}

void TrayMenuManager::buildNotLoggedInMenu() {
  pTrayMenu->addAction(pLoginAction.get());
  pTrayMenu->addSeparator();
  pTrayMenu->addAction(pShowHideWindow.get());
  pTrayMenu->addSeparator();
  pTrayMenu->addAction(pQuitAction.get());
}

void TrayMenuManager::buildNotConnectedMenu(
    const TailStatus &pTailStatus) {
  // Tailscale is already bringing the connection up, so Connect would do nothing
  const bool connecting = pTailStatus.backendState == "Starting" || pTailStatus.backendState == "Running";
  pTrayMenu->addAction(connecting ? pConnecting.get() : pConnect.get());
  pTrayMenu->addSeparator();

  if (pTailStatus.user.id > 0)
    pThisDevice->setText(pTailStatus.user.loginName);
  pTrayMenu->addAction(pThisDevice.get());
  auto *actions = acquireSubMenu(QStringLiteral("custom_actions"), tr("Custom Actions"));
  pTrayMenu->addMenu(actions);

  actions->addAction(pRestartTailscale.get());
  actions->addAction(pRefreshLocalDns.get());
  pTrayMenu->addSeparator();
  pTrayMenu->addAction(pShowHideWindow.get());
  pTrayMenu->addSeparator();
  pTrayMenu->addAction(pQuitAction.get());

  buildAccountsMenu();
}

void TrayMenuManager::buildConnectedMenu(const TailStatus &pTailStatus) {
  pTrayMenu->addAction(pConnected.get());
  pTrayMenu->addAction(pDisconnect.get());

  pTrayMenu->addSeparator();

  pThisDevice->setText(pTailStatus.user.loginName);
  pTrayMenu->addAction(pThisDevice.get());

  auto *netDevs = acquireSubMenu(QStringLiteral("network_devices"), tr("Network devices"));
  pTrayMenu->addMenu(netDevs);
  for (const auto &dev : pTailStatus.peers) {

    // We do not want to show mullvad nodes in the network devices list at all.
    // TODO: Do we want a setting for showing them in a separate menu or
    // something?
    if (dev.isMullvadExitNode()) {
      continue;
    }

    if (dev.id != pTailStatus.self.id) {
      auto name = dev.getShortDnsName();
      if (!dev.online) {
        auto *action = netDevs->addAction(name + tr(" (offline)"));
        action->setEnabled(false);
      } else {
        const auto &ipAddresses = dev.tailscaleIPs;
        QString ipStr;

        if (ipAddresses.count() > 0) {
          ipStr = " (" + ipAddresses.first() + ")";
        }

        auto *deviceMenu =
            acquireSubMenu(QStringLiteral("device:") + dev.id, name + ipStr);
        netDevs->addMenu(deviceMenu);
        auto *sendFileAction = deviceMenu->addAction(tr("Send file"));
        connect(sendFileAction, &QAction::triggered, this, [this, name](bool) {
          QFileDialog dialog(nullptr, "Send file to " + name, QDir::homePath(),
                             "All files (*)");
          dialog.setFileMode(QFileDialog::ExistingFiles);
          dialog.setViewMode(QFileDialog::Detail);
          auto result = dialog.exec();
          if (result != QDialog::Accepted)
            return;

          if (dialog.selectedFiles().count() < 1)
            return;

          const QString file = dialog.selectedFiles().first();
          qDebug() << "Will send file " << file << " to " << name;

          // The user data will be cleaned up when the signal is triggered back
          // to us
          pTailRunner->sendFile(name, file, new QString(file));
        });

        deviceMenu->addSeparator();

        auto *copyWithMenu =
            acquireSubMenu(QStringLiteral("device_copy:") + dev.id, tr("Copy"));
        deviceMenu->addMenu(copyWithMenu);

        const auto addCopyAction =
            [this, copyWithMenu, name](const QString &value,
                                       bool isIpAddress) {
              auto *valueMenu = copyWithMenu->addAction(value);
              connect(valueMenu, &QAction::triggered, this,
                      [this, value, name, isIpAddress](bool) {
                QClipboard *clipboard = QApplication::clipboard();
                clipboard->setText(value, QClipboard::Clipboard);
                if (isIpAddress) {
                  emit ipAddressCopiedToClipboard(value, name);
                }
              });
            };

        for (const auto &ip : dev.tailscaleIPs) {
          addCopyAction(ip, true);
        }

        addCopyAction(name, false);
        auto fullHostname = dev.dnsName;
        if (fullHostname.endsWith('.')) {
          fullHostname.chop(1);
        }
        if (fullHostname.isEmpty()) {
          fullHostname = dev.hostName;
        }
        if (fullHostname != name) {
          addCopyAction(fullHostname, false);
        }

        if (!scripts.isEmpty() && !dev.tailscaleIPs.isEmpty()) {

          auto *scriptsMenu = acquireSubMenu(
              QStringLiteral("device_scripts:") + dev.id, tr("Scriptable Actions"));
          deviceMenu->addMenu(scriptsMenu);

          const auto &ip = dev.tailscaleIPs.first();
          for (const auto &script : scripts) {
            QFileInfo fileInfo(script);
            QAction *fileAction = scriptsMenu->addAction(fileInfo.baseName());
            auto dnsName = dev.dnsName;
            connect(fileAction, &QAction::triggered, this,
                    [fileInfo, ip, dnsName]() {
                      qDebug()
                          << "Running script: " << fileInfo.absoluteFilePath();
                      qint64 pid = 0;
                      auto success = QProcess::startDetached(
                          fileInfo.absoluteFilePath(), {ip, dnsName},
                          fileInfo.absolutePath(), &pid);
                      if (!success) {
                        qWarning() << "Failed to start script: "
                                   << fileInfo.absoluteFilePath();
                      }

                      if (pid != 0) {
                        qDebug() << "Started script with PID: " << pid;
                      }
                    });
          }
        }
      }
    }
  }

  // Tail drives
  if (settings.tailDriveEnabled()) {
    auto *drives = acquireSubMenu(QStringLiteral("drives"), tr("Drives"));
    pTrayMenu->addMenu(drives);
    if (!pTailStatus.drivesConfigured && pTailStatus.drives.count() < 1) {
      auto *action =
          drives->addAction(tr("Not configured, click to configure"));
      connect(action, &QAction::triggered, this, [this](bool) {
        // Open help link in browser
        QDesktopServices::openUrl(
            QUrl("https://tailscale.com/kb/1369/taildrive"));
      });
    } else {
#if defined(DAVFS_ENABLED)
      auto *addAction = drives->addAction(tr("Add drive"));
      connect(addAction, &QAction::triggered, this, [this](bool) {
        ManageDriveWindow wnd(TailDriveInfo{},
                              reinterpret_cast<QWidget *>(this->parent()));
        auto result = wnd.exec();
        if (result == QDialog::Accepted) {
          pTailRunner->addDrive(wnd.driveInfo());
        }
      });

      auto *mountAction = drives->addAction(tr("Mount remote drives"));
      connect(mountAction, &QAction::triggered, this, [this](bool) {
        static QString remote(KnownValues::tailDavFsUrl);
        static QString fsType("davfs");
        const QString mountPath = settings.tailDriveMountPath();
        const QDir mountDir(mountPath);
        qDebug() << "Will try to mount " << fsType << " to local path "
                 << mountPath;

        if (!mountDir.exists()) {
          SysCommand mkDirCmd{};
          mkDirCmd.makeDir(mountPath);
          (void)mkDirCmd.waitForFinished();
        }

        SysCommand mountCmd{};
        mountCmd.mountFs(remote, mountPath, fsType, "", true);
        (void)mountCmd.waitForFinished();
      });

      if (pTailStatus.drives.count() > 0) {
        drives->addSeparator();
      }

      for (const auto &drive : pTailStatus.drives) {
        auto *driveMenu = acquireSubMenu(QStringLiteral("drive:") + drive.name, drive.name);
        drives->addMenu(driveMenu);

        auto *renameAction = driveMenu->addAction(tr("Rename"));
        connect(renameAction, &QAction::triggered, this, [this, drive](bool) {
          ManageDriveWindow wnd(drive,
                                reinterpret_cast<QWidget *>(this->parent()));
          auto result = wnd.exec();
          if (result == QDialog::Accepted) {
            const auto &newName = wnd.driveInfo().name;
            if (newName.compare(drive.name, Qt::CaseInsensitive) != 0) {
              pTailRunner->renameDrive(drive, newName);
            }
          }
        });

        auto *removeAction = driveMenu->addAction(tr("Stop Sharing"));
        connect(removeAction, &QAction::triggered, this,
                [this, drive](bool) { pTailRunner->removeDrive(drive); });

        driveMenu->addSeparator();

        auto *openAction = driveMenu->addAction(tr("Open in file manager"));
        connect(openAction, &QAction::triggered, this, [this, drive](bool) {
          QDesktopServices::openUrl(
              QUrl::fromLocalFile(QDir::toNativeSeparators(drive.path)));
        });
      }
#endif
    }
  }

  pTrayMenu->addSeparator();

  auto *actions = acquireSubMenu(QStringLiteral("custom_actions"), tr("Custom Actions"));
  pTrayMenu->addMenu(actions);
  actions->addAction(pRestartTailscale.get());
  actions->addAction(pRefreshLocalDns.get());

  pTrayMenu->addSeparator();

  auto *exitNodes = acquireSubMenu(QStringLiteral("exit_nodes"), tr("Exit nodes"));
  pTrayMenu->addMenu(exitNodes);

  exitNodes->addAction(pExitNodeNone.get());

  bool hasMullvadNodes = false;
  for (int i = 0; i < pTailStatus.peers.size(); i++) {
    const auto &dev = pTailStatus.peers[i];
    if (dev.id == pTailStatus.self.id) {
      // Ignore self
      continue;
    }

    if (dev.exitNodeOption) {
      if (dev.isMullvadExitNode()) {
        hasMullvadNodes = true;
        continue;
      }

      auto name = dev.getShortDnsName();
      if (!dev.online) {
        name += tr(" (offline)");
      }

      auto *action = exitNodes->addAction(name);

      action->setCheckable(true);
      action->setChecked(dev.exitNode);
      action->setData(name);

      if (dev.exitNode) {
        pExitNodeNone->setChecked(false);
        pExitNodeNone->setEnabled(true);
      }

      // You can't use a exit node if you are advertising as exit node
      action->setEnabled(dev.online && !settings.advertiseAsExitNode());

      connect(action, &QAction::triggered, this, [this, action](bool) {
        auto devName = QString{};

        bool isChecked = action->isChecked();
        pExitNodeNone->setChecked(!isChecked);

        if (isChecked) {
          devName = action->data().toString();
        }

        pExitNodeNone->setChecked(devName.isEmpty());
        pTailRunner->setExitNode(devName);
      });
    }
  }

  if (hasMullvadNodes) {
    exitNodes->addSeparator();

    auto *mullvadExitNodes =
        acquireSubMenu(QStringLiteral("mullvad_exit_nodes"), tr("Mullvad Exit Nodes"));
    exitNodes->addMenu(mullvadExitNodes);

    auto mapByCountryAndCity = pTailStatus.getMullvadExitNodesByCountry();

    for (const auto &country : mapByCountryAndCity.keys()) {
      const auto &countryMap = mapByCountryAndCity[country];
      auto *countryMenu =
          acquireSubMenu(QStringLiteral("mullvad_country:") + country, country);
      mullvadExitNodes->addMenu(countryMenu);

      for (const auto &city : countryMap.keys()) {
        auto *cityMenu = acquireSubMenu(
            QStringLiteral("mullvad_city:") + country + QLatin1Char('\x1f') + city, city);
        countryMenu->addMenu(cityMenu);

        const auto &peers = countryMap[city];
        for (const auto &peer : peers) {
          auto dnsName = peer.getShortDnsName();
          if (dnsName.isEmpty()) {
            continue; // Skip if no DNS name
          }
          if (!peer.online) {
            dnsName += tr(" (offline)");
          }

          auto *action = cityMenu->addAction(dnsName);

          action->setCheckable(true);
          action->setChecked(peer.exitNode);
          action->setData(peer.dnsName);

          if (peer.exitNode) {
            pExitNodeNone->setChecked(false);
            pExitNodeNone->setEnabled(true);
          }

          // Only enable if online
          action->setEnabled(peer.online);

          connect(action, &QAction::triggered, this, [this, action](bool) {
            auto devName = QString{};

            bool isChecked = action->isChecked();
            pExitNodeNone->setChecked(!isChecked);

            if (isChecked) {
              devName = action->data().toString();
            }

            pExitNodeNone->setChecked(devName.isEmpty());
            pTailRunner->setExitNode(devName);
          });
        }
      }
    }
  }

  exitNodes->addSeparator();

  QAction *runExitNode = exitNodes->addAction(tr("Run as exit node"));

  runExitNode->setCheckable(true);
  runExitNode->setChecked(settings.advertiseAsExitNode());
  connect(runExitNode, &QAction::triggered, this, [this, runExitNode](bool) {
    settings.advertiseAsExitNode(runExitNode->isChecked());
    settings.save();
    pTailRunner->start();
  });

  QAction *exitNodeAllowNwAccess =
      exitNodes->addAction(tr("Allow local network access"));

  exitNodeAllowNwAccess->setCheckable(true);
  exitNodeAllowNwAccess->setChecked(settings.exitNodeAllowLanAccess());
  exitNodeAllowNwAccess->setEnabled(true); // This can be set even when not running as exit node
  connect(exitNodeAllowNwAccess, &QAction::triggered, this,
          [this, exitNodeAllowNwAccess](bool) {
            settings.exitNodeAllowLanAccess(exitNodeAllowNwAccess->isChecked());
            settings.save();
            pTailRunner->start();
          });

  pTrayMenu->addSeparator();
  pTrayMenu->addAction(pShowHideWindow.get());
  pTrayMenu->addSeparator();
  pTrayMenu->addAction(pQuitAction.get());

  buildAccountsMenu();
}

void TrayMenuManager::buildAccountsMenu() {
  pAccountsMenu->clear();
  for (const auto &acc : accounts) {
    const bool isActive = acc.account.endsWith('*');
    auto accountName = acc.account;
    if (isActive) {
      accountName = accountName.chopped(1);
      pThisDevice->setText(accountName);
    }

    auto *accountAction =
        pAccountsMenu->addAction(acc.tailnet + " (" + accountName + ")");
    accountAction->setCheckable(true);
    accountAction->setChecked(isActive);
    accountAction->setData(acc.id);
    connect(accountAction, &QAction::triggered, this,
            [this, accountAction](bool) {
              pTailRunner->switchAccount(accountAction->data().toString());
            });
  }
}

void TrayMenuManager::setupWellKnownActions() const {
  connect(pLoginAction.get(), &QAction::triggered, this,
          [this](bool) { pTailRunner->login(); });

  connect(pConnect.get(), &QAction::triggered, this,
          [this](bool) { pTailRunner->start(); });

  connect(pDisconnect.get(), &QAction::triggered, this,
          [this](bool) { pTailRunner->stop(); });

  // Opens the window on whichever tab it was left on, or hides it when it's open
  connect(pShowHideWindow.get(), &QAction::triggered, this, [this](bool) {
    auto *wnd = dynamic_cast<MainWindow *>(this->parent());
    if (wnd->isVisible())
      wnd->hide();
    else
      wnd->showWindow();
  });

  connect(pThisDevice.get(), &QAction::triggered, this, [this](bool) {
    auto *wnd = dynamic_cast<MainWindow *>(this->parent());
    wnd->showAccountsTab();
  });

  connect(pExitNodeNone.get(), &QAction::triggered, this, [this](bool) {
    pExitNodeNone->setEnabled(false);
    pTailRunner->setExitNode("");
  });

  connect(pQuitAction.get(), &QAction::triggered, qApp, [this](bool) {
    auto *wnd = dynamic_cast<MainWindow *>(this->parent());
    wnd->shutdown();
    qApp->quit();
  });

  connect(pSysTray.get(), &QSystemTrayIcon::activated, this,
          [this](QSystemTrayIcon::ActivationReason reason) {
            auto *wnd = dynamic_cast<MainWindow*>(this->parent());
            if (reason == QSystemTrayIcon::ActivationReason::Trigger) {
              if (wnd->isVisible())
                wnd->hide();
              else {
                // NOTE: When settings are read, they will call settings to UI
                // so will be in sync on show
                pTailRunner->readSettings();
                wnd->showWindow();
              }
            }
            else if (reason == QSystemTrayIcon::ActivationReason::MiddleClick) {
                // Toggle "on/off" on middle click
                if (lastKnownState == TailState::Connected) {
                    pTailRunner->stop();
                }
                else if (lastKnownState == TailState::NotConnected) {
                    pTailRunner->start();
                }
            }
        }
    );

  connect(pRestartTailscale.get(), &QAction::triggered, this,
          [this](bool) { pSysCommand->restartTailscaleDaemon(); });

  connect(pRefreshLocalDns.get(), &QAction::triggered, this,
          [this](bool) { pSysCommand->refreshDns(); });
}
