#ifndef TRAYMENUMANAGER_H
#define TRAYMENUMANAGER_H

#include <memory>

#include <QByteArray>
#include <QHash>
#include <QSystemTrayIcon>
#include <QMenu>
#include <QString>

#include "TailRunner.h"
#include "TailSettings.h"
#include "SysCommand.h"
#include "ScriptManager.h"

#include "ThemeManager.h"

class TrayMenuManager : public QObject
{
    Q_OBJECT
public:
    explicit TrayMenuManager(TailSettings& s, TailRunner* runner, ThemeManager& tm,
                             ScriptManager* scriptManager, QObject* parent = nullptr);
    ~TrayMenuManager() override;

    void windowVisibilityChanged(bool visible);
    void onAccountsListed(const QList<TailAccountInfo>& foundAccounts);
    void stateChangedTo(TailState newState, const TailStatus& pTailStatus);

    [[nodiscard]] QSystemTrayIcon* trayIcon() const { return pSysTray.get(); }

signals:
    void ipAddressCopiedToClipboard(const QString& ipAddress, const QString& hostname);

private:
    QList<TailAccountInfo> accounts;
    TailSettings& settings;
    TailRunner* pTailRunner;
    ThemeManager& themeManager;
    ScriptManager* pScriptManager;
    // Destroy pSysTray before pTrayMenu so the platform tray releases the menu first
    std::unique_ptr<QMenu> pTrayMenu;
    std::unique_ptr<QSystemTrayIcon> pSysTray;
    QMenu* pAccountsMenu = nullptr;
    QHash<QString, QMenu*> reusableSubMenus;
    std::unique_ptr<QAction> pQuitAction;
    std::unique_ptr<QAction> pLoginAction;
    std::unique_ptr<QAction> pLogoutAction;
    std::unique_ptr<QAction> pConnected;
    std::unique_ptr<QAction> pConnect;
    std::unique_ptr<QAction> pConnecting;
    std::unique_ptr<QAction> pDisconnect;
    std::unique_ptr<QAction> pShowHideWindow;
    std::unique_ptr<QAction> pThisDevice;
    std::unique_ptr<QAction> pExitNodeNone;
    std::unique_ptr<QAction> pRefreshLocalDns;
    std::unique_ptr<QAction> pRestartTailscale;
    std::unique_ptr<SysCommand> pSysCommand;
    QStringList scripts;
    TailState lastKnownState;
    QByteArray lastMenuSignature;
    bool hasBuiltMenu = false;
    bool hasSetTrayIcon = false;
    bool lastIconConnected = false;
    bool lastIconDarkMode = false;

private:
    QMenu* acquireSubMenu(const QString& key, const QString& title);
    void clearMenusForRebuild();
    void updateTrayIcon(bool connected);
    [[nodiscard]] QByteArray buildMenuSignature(TailState state, const TailStatus& pTailStatus,
                                                const QStringList& currentScripts) const;

    void buildNotLoggedInMenu();
    void buildNotConnectedMenu(const TailStatus& pTailStatus);
    void buildConnectedMenu(const TailStatus& pTailStatus);
    void buildAccountsMenu();

    void setupWellKnownActions() const;
};

#endif //TRAYMENUMANAGER_H
