#ifndef QMLDEVICEADAPTER_H
#define QMLDEVICEADAPTER_H

#include <QAbstractListModel>
#include <QObject>
#include <QSortFilterProxyModel>

#include "../models/Models.h"

class TailRunner;

/// Role model over the tailnet's peers. Kept next to its only consumer so the roles and the
/// display rules stay in one place.
class QmlDevicesModel final : public QAbstractListModel {
    Q_OBJECT
public:
    enum Roles {
        PeerIndexRole = Qt::UserRole + 1,
        DisplayNameRole,
        IpAddressRole,
        IsOnlineRole,
    };

    explicit QmlDevicesModel(QObject* parent = nullptr)
        : QAbstractListModel(parent) { }

    /// Replaces the peer list. `peers` is the full list in daemon order; each row keeps its index
    /// so the context menu actions can find the peer again.
    void setPeers(const QList<TailDeviceInfo>& peers, long long currentUserId) {
        beginResetModel();
        m_peers = peers;
        m_currentUserId = currentUserId;
        endResetModel();

        emit devicesChanged();
    }

    [[nodiscard]] int rowCount(const QModelIndex& parent = QModelIndex()) const override {
        if (parent.isValid())
            return 0;

        return static_cast<int>(m_peers.count());
    }

    [[nodiscard]] QVariant data(const QModelIndex& index, int role) const override {
        if (!index.isValid() || index.row() >= m_peers.count())
            return {};

        const auto& peer = m_peers.at(index.row());

        switch (role) {
            case PeerIndexRole: return index.row();
            case DisplayNameRole: return displayNameOf(peer, m_currentUserId);
            case IpAddressRole: return peer.tailscaleIPs.isEmpty() ? QString{} : peer.tailscaleIPs.first();
            case IsOnlineRole: return peer.online;
            default: return {};
        }
    }

    [[nodiscard]] QHash<int, QByteArray> roleNames() const override {
        return {
            { PeerIndexRole, "peerIndex" },
            { DisplayNameRole, "displayName" },
            { IpAddressRole, "ipAddress" },
            { IsOnlineRole, "isOnline" },
        };
    }

signals:
    void devicesChanged();

private:
    /// Peers of the current user show their short name, anyone else's shows the full DNS name so
    /// it is clear which tailnet they belong to. Falls back to the host name, then to a marker.
    [[nodiscard]] static QString displayNameOf(const TailDeviceInfo& peer, long long currentUserId) {
        auto displayName = peer.getShortDnsName();

        if (peer.userId != currentUserId) {
            displayName = peer.dnsName.endsWith(QLatin1Char('.')) ? peer.dnsName.chopped(1)
                                                                  : peer.dnsName;
        }

        if (displayName.isEmpty()) {
            displayName = peer.hostName;

            if (displayName.isEmpty()) {
                return QStringLiteral("<unknown>");
            }
        }

        return displayName;
    }

private:
    QList<TailDeviceInfo> m_peers;
    long long m_currentUserId = 0;
};

/// Filters QmlDevicesModel down to the peers whose `isOnline` role matches. The Devices page
/// shows Online and Offline cards, so each card gets one of these instead of rebuilding a JS array
/// on every devicesChanged; the proxy follows the source model's reset and re-filters itself.
class QmlOnlineFilterModel final : public QSortFilterProxyModel {
    Q_OBJECT
public:
    explicit QmlOnlineFilterModel(bool online, QObject* parent = nullptr)
        : QSortFilterProxyModel(parent)
        , m_online(online) { }

protected:
    [[nodiscard]] bool filterAcceptsRow(int sourceRow, const QModelIndex& sourceParent) const override {
        const auto* model = sourceModel();

        if (model == nullptr || !model->index(sourceRow, 0, sourceParent).isValid())
            return false;

        const bool isOnline = model->data(model->index(sourceRow, 0, sourceParent),
                                          QmlDevicesModel::IsOnlineRole).toBool();

        return isOnline == m_online;
    }

private:
    bool m_online;
};

/// Exposes the peer list and the per-peer actions to QML.
///
/// This replaces DevicesTabUiManager: the Online/Offline tree is now a flat model with an
/// `isOnline` role that QML groups through the filter proxies below, and the context menu's
/// Send file / Copy actions are invokables.
class QmlDeviceAdapter final : public QObject {
    Q_OBJECT

    /// The peers, as a role model so the QML ListView can render it.
    Q_PROPERTY(QAbstractItemModel* devices READ devicesModel CONSTANT)

    /// The online peers only, for the Online card.
    Q_PROPERTY(QAbstractItemModel* onlineDevices READ onlineDevicesModel CONSTANT)

    /// The offline peers only, for the Offline card.
    Q_PROPERTY(QAbstractItemModel* offlineDevices READ offlineDevicesModel CONSTANT)

public:
    explicit QmlDeviceAdapter(TailRunner* runner, QObject* parent = nullptr);

    [[nodiscard]] QAbstractItemModel* devicesModel() const { return const_cast<QmlDevicesModel*>(&devicesListModel); }

    [[nodiscard]] QAbstractItemModel* onlineDevicesModel() const { return const_cast<QmlOnlineFilterModel*>(&onlineFilter); }

    [[nodiscard]] QAbstractItemModel* offlineDevicesModel() const { return const_cast<QmlOnlineFilterModel*>(&offlineFilter); }

    /// Called by MainWindow whenever the tail status changes.
    void syncToUi(const TailStatus& status);

    /// Sends `filePath` to the peer at `peerIndex`, as the context menu's Send file did.
    Q_INVOKABLE void sendFile(int peerIndex);

    /// Copies `value` to the clipboard. When it is an IP address a notification is emitted, as in
    /// the widget UI. `peerIndex` names the peer the notification should mention.
    Q_INVOKABLE void copyToClipboard(int peerIndex, const QString& value, bool isIpAddress);

    /// The number of Tailscale IPs the peer at `peerIndex` has, so the context menu can list them
    /// all. The model only exposes the first one as a role.
    Q_INVOKABLE int ipCountForPeer(int peerIndex) const;

    /// The `i`:th Tailscale IP of the peer at `peerIndex`, or an empty string when out of range.
    Q_INVOKABLE QString ipForPeer(int peerIndex, int i) const;

    /// The full hostname of the peer at `peerIndex` (dnsName without a trailing dot, falling back
    /// to the host name), or an empty string when it has none. The context menu copies this
    /// alongside the short name, as the widget UI did.
    Q_INVOKABLE QString fullHostnameForPeer(int peerIndex) const;

signals:
    void devicesChanged();
    void ipAddressCopiedToClipboard(const QString& ipAddress, const QString& hostname);

private:
    TailRunner* pTailRunner;
    TailStatus pTailStatus{};

    QmlDevicesModel devicesListModel{this};

    QmlOnlineFilterModel onlineFilter{true, this};
    QmlOnlineFilterModel offlineFilter{false, this};
};

#endif // QMLDEVICEADAPTER_H
