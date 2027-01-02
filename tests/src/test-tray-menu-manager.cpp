#include <QAction>
#include <QCoreApplication>
#include <QDateTime>
#include <QFile>
#include <QJsonDocument>
#include <QMenu>
#include <QObject>
#include <QSet>
#include <QTemporaryDir>
#include <QTest>

#include "../../src/ScriptManager.h"
#include "../../src/TailRunner.h"
#include "../../src/TailSettings.h"
#include "../../src/ThemeManager.h"
#include "../../src/TrayMenuManager.h"
#include "../../src/models/Models.h"
#include "../src/qml/QmlAccountAdapter.h"

namespace {

TailStatus loadMullvadFixture() {
    const QString path =
        QCoreApplication::applicationDirPath() + "/data/tail-status-mullvad.json";
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        return TailStatus{};
    }
    const auto json = QJsonDocument::fromJson(file.readAll());
    file.close();
    return TailStatus::parse(json.object());
}

void collectSubMenus(QMenu* root, QSet<QMenu*>& out) {
    if (!root)
        return;
    for (QAction* act : root->actions()) {
        if (QMenu* sub = act->menu()) {
            if (!out.contains(sub)) {
                out.insert(sub);
                collectSubMenus(sub, out);
            }
        }
    }
}

QMenu* findSubMenuByPrefix(QMenu* parent, const QString& prefix) {
    if (!parent)
        return nullptr;
    for (QAction* act : parent->actions()) {
        if (QMenu* sub = act->menu()) {
            if (sub->title().startsWith(prefix))
                return sub;
        }
    }
    return nullptr;
}

} // namespace

class TestTrayMenuManager : public QObject {
    Q_OBJECT

private slots:
    void initTestCase() {
        QVERIFY(tempConfigDir.isValid());
        qputenv("XDG_CONFIG_HOME", tempConfigDir.path().toUtf8());
        QCoreApplication::setOrganizationName("grenangen-test");
        QCoreApplication::setApplicationName("tail-tray-test");
    }

    void testUnchangedStatusDoesNotRecreateSubmenus() {
        const TailStatus status = loadMullvadFixture();
        QVERIFY(!status.peers.isEmpty());

        TailSettings settings;
        TailRunner runner(settings);
        ThemeManager themeManager;
        ScriptManager scriptManager(settings);
        TrayMenuManager trayManager(settings, &runner, themeManager, &scriptManager);

        TailAccountInfo acc;
        acc.id = "abcd";
        acc.tailnet = "example.ts.net";
        acc.account = "user@example.com*";
        trayManager.onAccountsListed({acc});

        trayManager.stateChangedTo(TailState::Connected, status);
        QCoreApplication::processEvents();
        QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);

        QMenu* rootMenu = trayManager.trayIcon()->contextMenu();
        QVERIFY(rootMenu != nullptr);

        QSet<QMenu*> initialSubMenus;
        collectSubMenus(rootMenu, initialSubMenus);
        QVERIFY(initialSubMenus.size() > 10);

        int destroyedSubMenus = 0;
        for (QMenu* sub : std::as_const(initialSubMenus)) {
            connect(sub, &QObject::destroyed, this, [&destroyedSubMenus]() {
                ++destroyedSubMenus;
            });
        }

        QMenu* initialNetDevs = findSubMenuByPrefix(rootMenu, "Network devices");
        QMenu* initialExitNodes = findSubMenuByPrefix(rootMenu, "Exit nodes");
        QVERIFY(initialNetDevs != nullptr);
        QVERIFY(initialExitNodes != nullptr);

        for (int i = 0; i < 20; ++i) {
            trayManager.stateChangedTo(TailState::Connected, status);
            QCoreApplication::processEvents();
            QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
        }

        QCOMPARE(destroyedSubMenus, 0);
        QCOMPARE(findSubMenuByPrefix(rootMenu, "Network devices"), initialNetDevs);
        QCOMPARE(findSubMenuByPrefix(rootMenu, "Exit nodes"), initialExitNodes);
    }

    void testChangingStatusReusesSubmenusAndUpdatesContent() {
        TailStatus status = loadMullvadFixture();
        QVERIFY(!status.peers.isEmpty());

        int targetPeerIdx = -1;
        for (int i = 0; i < status.peers.size(); ++i) {
            const auto& p = status.peers[i];
            if (!p.isMullvadExitNode() && p.id != status.self.id && p.online && !p.tailscaleIPs.isEmpty()) {
                targetPeerIdx = i;
                break;
            }
        }
        QVERIFY(targetPeerIdx >= 0);
        const QString peerShortName = status.peers[targetPeerIdx].getShortDnsName();

        TailSettings settings;
        TailRunner runner(settings);
        ThemeManager themeManager;
        ScriptManager scriptManager(settings);
        TrayMenuManager trayManager(settings, &runner, themeManager, &scriptManager);

        TailAccountInfo acc;
        acc.id = "abcd";
        acc.tailnet = "example.ts.net";
        acc.account = "user@example.com*";
        trayManager.onAccountsListed({acc});

        trayManager.stateChangedTo(TailState::Connected, status);
        QCoreApplication::processEvents();
        QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);

        QMenu* rootMenu = trayManager.trayIcon()->contextMenu();
        QVERIFY(rootMenu != nullptr);

        QSet<QMenu*> trackedSubMenus;
        collectSubMenus(rootMenu, trackedSubMenus);
        QVERIFY(trackedSubMenus.size() > 10);

        int destroyedSubMenus = 0;
        for (QMenu* sub : std::as_const(trackedSubMenus)) {
            connect(sub, &QObject::destroyed, this, [&destroyedSubMenus]() {
                ++destroyedSubMenus;
            });
        }

        const int baselineNetDevsActions =
            findSubMenuByPrefix(rootMenu, "Network devices")->actions().size();
        const int baselineExitNodeActions =
            findSubMenuByPrefix(rootMenu, "Exit nodes")->actions().size();

        for (int i = 0; i < 10; ++i) {
            // Peer goes offline
            status.peers[targetPeerIdx].online = false;
            trayManager.stateChangedTo(TailState::Connected, status);
            QCoreApplication::processEvents();
            QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);

            QMenu* netDevs = findSubMenuByPrefix(rootMenu, "Network devices");
            QVERIFY(netDevs != nullptr);
            bool foundOfflineAction = false;
            for (QAction* act : netDevs->actions()) {
                if (act->text() == peerShortName + " (offline)" && !act->isEnabled() && !act->menu()) {
                    foundOfflineAction = true;
                    break;
                }
            }
            QVERIFY(foundOfflineAction);

            // Peer comes back online with updated IP
            status.peers[targetPeerIdx].online = true;
            const QString newIp = QString("100.64.0.%1").arg(10 + i);
            status.peers[targetPeerIdx].tailscaleIPs[0] = newIp;
            trayManager.stateChangedTo(TailState::Connected, status);
            QCoreApplication::processEvents();
            QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);

            QMenu* devMenu = findSubMenuByPrefix(netDevs, peerShortName + " (" + newIp + ")");
            QVERIFY(devMenu != nullptr);
            QMenu* copyMenu = findSubMenuByPrefix(devMenu, "Copy");
            QVERIFY(copyMenu != nullptr);
            bool foundNewIpCopy = false;
            for (QAction* act : copyMenu->actions()) {
                if (act->text() == newIp) {
                    foundNewIpCopy = true;
                    break;
                }
            }
            QVERIFY(foundNewIpCopy);
        }

        // Transition disconnected -> connected
        trayManager.stateChangedTo(TailState::NotConnected, status);
        QCoreApplication::processEvents();
        QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);

        trayManager.stateChangedTo(TailState::Connected, status);
        QCoreApplication::processEvents();
        QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);

        QCOMPARE(destroyedSubMenus, 0);
        QCOMPARE(findSubMenuByPrefix(rootMenu, "Network devices")->actions().size(),
                 baselineNetDevsActions);
        QCOMPARE(findSubMenuByPrefix(rootMenu, "Exit nodes")->actions().size(),
                 baselineExitNodeActions);
    }

    void testThemeIconsKeepStableCacheKey() {
        ThemeManager themeManager;
        themeManager.setOverride("dark");
        const qint64 darkOn1 = themeManager.getConnectedTrayIcon().cacheKey();
        const qint64 darkOn2 = themeManager.getConnectedTrayIcon().cacheKey();
        const qint64 darkOff1 = themeManager.getDisconnectedTrayIcon().cacheKey();
        const qint64 darkOff2 = themeManager.getDisconnectedTrayIcon().cacheKey();
        QCOMPARE(darkOn1, darkOn2);
        QCOMPARE(darkOff1, darkOff2);

        themeManager.setOverride("light");
        const qint64 lightOn1 = themeManager.getConnectedTrayIcon().cacheKey();
        const qint64 lightOn2 = themeManager.getConnectedTrayIcon().cacheKey();
        const qint64 lightOff1 = themeManager.getDisconnectedTrayIcon().cacheKey();
        const qint64 lightOff2 = themeManager.getDisconnectedTrayIcon().cacheKey();
        QCOMPARE(lightOn1, lightOn2);
        QCOMPARE(lightOff1, lightOff2);
        QVERIFY(darkOn1 != lightOn1);
    }

    void testKeyExpiryNeverWhenNoDate() {
        TailStatus status = loadMullvadFixture();
        QVERIFY(status.user.id > 0);

        // The fixture has a real expiry date, so simulate the never-expiring case by clearing it.
        status.self.keyExpiry = QDateTime{};

        TailSettings settings;
        QmlAccountAdapter adapter(nullptr, settings);
        adapter.onTailStatusChanged(status);

        QCOMPARE(adapter.keyExpiry(), QStringLiteral("Never"));
    }

    void testKeyExpiryRelativeWhenDateSet() {
        TailStatus status = loadMullvadFixture();
        QVERIFY(status.user.id > 0);

        // The fixture's date (2025-11-04) is in the past, so use a clearly future one to check
        // the relative formatting rather than the "less then 1 day" fallback.
        status.self.keyExpiry = QDateTime::currentDateTimeUtc().addYears(1);

        TailSettings settings;
        QmlAccountAdapter adapter(nullptr, settings);
        adapter.onTailStatusChanged(status);

        QVERIFY(!adapter.keyExpiry().isEmpty());
        QVERIFY(adapter.keyExpiry() != QStringLiteral("Never"));
    }

private:
    QTemporaryDir tempConfigDir;
};

QTEST_MAIN(TestTrayMenuManager)
#include "test-tray-menu-manager.moc"
