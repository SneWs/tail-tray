#include "QmlDeviceAdapter.h"

#include "../TailRunner.h"

#include <QClipboard>
#include <QFileDialog>
#include <QGuiApplication>

QmlDeviceAdapter::QmlDeviceAdapter(TailRunner* runner, QObject* parent)
    : QObject(parent)
    , pTailRunner(runner) {
    onlineFilter.setSourceModel(&devicesListModel);
    offlineFilter.setSourceModel(&devicesListModel);
}

void QmlDeviceAdapter::syncToUi(const TailStatus& status) {
    pTailStatus = status;

    devicesListModel.setPeers(status.peers, status.user.id);
}

void QmlDeviceAdapter::sendFile(int peerIndex) {
    if (peerIndex < 0 || peerIndex >= pTailStatus.peers.size())
        return;

    const auto& peer = pTailStatus.peers.at(peerIndex);
    const auto name = peer.getShortDnsName();

    QFileDialog dialog(nullptr, tr("Send file to ") + name, QDir::homePath(),
                       tr("All files (*)"));
    dialog.setFileMode(QFileDialog::ExistingFiles);
    dialog.setViewMode(QFileDialog::Detail);

    const auto result = dialog.exec();
    if (result != QDialog::Accepted)
        return;

    if (dialog.selectedFiles().count() < 1)
        return;

    const QString file = dialog.selectedFiles().first();
    qDebug() << "Will send file " << file << " to " << name;

    // The user data is cleaned up when the signal is triggered back to us.
    pTailRunner->sendFile(name, file, new QString(file));
}

void QmlDeviceAdapter::copyToClipboard(int peerIndex, const QString& value, bool isIpAddress) {
    auto* clipboard = QGuiApplication::clipboard();
    clipboard->setText(value);

    if (isIpAddress) {
        // The notification reads better with the peer's name, so look it up here.
        auto hostname = value;
        if (peerIndex >= 0 && peerIndex < pTailStatus.peers.size()) {
            hostname = pTailStatus.peers.at(peerIndex).getShortDnsName();
        }

        emit ipAddressCopiedToClipboard(value, hostname);
    }
}

int QmlDeviceAdapter::ipCountForPeer(int peerIndex) const {
    if (peerIndex < 0 || peerIndex >= pTailStatus.peers.size())
        return 0;

    return pTailStatus.peers.at(peerIndex).tailscaleIPs.size();
}

QString QmlDeviceAdapter::ipForPeer(int peerIndex, int i) const {
    if (peerIndex < 0 || peerIndex >= pTailStatus.peers.size())
        return {};

    const auto& ips = pTailStatus.peers.at(peerIndex).tailscaleIPs;
    if (i < 0 || i >= ips.size())
        return {};

    return ips.at(i);
}

QString QmlDeviceAdapter::fullHostnameForPeer(int peerIndex) const {
    if (peerIndex < 0 || peerIndex >= pTailStatus.peers.size())
        return {};

    const auto& peer = pTailStatus.peers.at(peerIndex);

    auto fullHostname = peer.dnsName;
    if (fullHostname.endsWith(QLatin1Char('.'))) {
        fullHostname.chop(1);
    }

    if (fullHostname.isEmpty()) {
        fullHostname = peer.hostName;
    }

    return fullHostname;
}
