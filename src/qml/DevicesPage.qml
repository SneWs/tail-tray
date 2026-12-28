import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

/// The tailnet's peers, grouped into Online and Offline cards. Replaces tabDevices +
/// DevicesTabUiManager: the QTreeWidget is now a flat model from QmlDeviceAdapter that the
/// delegates group by their `isOnline` role, and the context menu's Send file / Copy actions
/// are invokables on the adapter.
Item {
    id: root

    // The peers, split by online state the same way the tree's top-level items were.
    property var onlinePeers: []
    property var offlinePeers: []

    // Qt 6.4's QML parser rejects scoped enums (Qt::UserRole) inside JS expressions, so the role
    // values are mirrored here as plain numbers. They match QmlDevicesModel::Roles in C++.
    readonly property int roleDisplayName: 102
    readonly property int roleIpAddress: 103
    readonly property int roleIsOnline: 104

    function rebuildGroups() {
        const online = [];
        const offline = [];

        const m = deviceAdapter.devices;

        for (var i = 0; i < m.count; ++i) {
            const idx = m.index(i, 0);

            if (m.data(idx, root.roleIsOnline)) // IsOnlineRole
                online.push({ index: i });
            else
                offline.push({ index: i });
        }

        onlinePeers = online;
        offlinePeers = offline;
    }

    Component.onCompleted: Qt.callLater(rebuildGroups)

    Connections {
        target: deviceAdapter

        function onDevicesChanged() {
            root.rebuildGroups();
        }
    }

    RowLayout {
        anchors.fill: parent
        spacing: Theme.spacingDouble

        // ------------------------------------------------------------------ Online card
        Rectangle {
            Layout.fillWidth: true
            Layout.alignment: Qt.AlignTop

            radius: Theme.cardRadius
            color: Theme.cardBackground
            border.color: Theme.cardBorder
            border.width: 1

            ColumnLayout {
                anchors.fill: parent
                anchors.margins: Theme.spacingUnit

                spacing: Theme.spacingHalf

                RowLayout {
                    Rectangle {
                        width: 10
                        height: 10

                        radius: Theme.cardRadius / 2

                        color: Theme.onlineDot
                    }

                    Label {
                        text: qsTr("Online")
                        font.bold: true

                        color: Theme.textPrimary
                    }

                    Item { Layout.fillWidth: true }
                }

                Rectangle { Layout.fillWidth: true; height: 1; color: Theme.separator }

                ListView {
                    id: onlineList

                    Layout.fillWidth: true
                    Layout.fillHeight: true

                    clip: true

                    model: root.onlinePeers

                    delegate: DeviceDelegate {
                        required property var modelData

                        peerIndex: modelData.index
                    }
                }

                Label {
                    Layout.alignment: Qt.AlignHCenter
                    visible: onlineList.count === 0

                    text: qsTr("No devices are online")
                    color: Theme.textMuted
                }

                Item { Layout.fillHeight: true }
            }
        }

        // ------------------------------------------------------------------ Offline card
        Rectangle {
            Layout.fillWidth: true
            Layout.alignment: Qt.AlignTop

            radius: Theme.cardRadius
            color: Theme.cardBackground
            border.color: Theme.cardBorder
            border.width: 1

            ColumnLayout {
                anchors.fill: parent
                anchors.margins: Theme.spacingUnit

                spacing: Theme.spacingHalf

                RowLayout {
                    Rectangle {
                        width: 10
                        height: 10

                        radius: Theme.cardRadius / 2

                        color: Theme.offlineDot
                    }

                    Label {
                        text: qsTr("Offline")
                        font.bold: true

                        color: Theme.textPrimary
                    }

                    Item { Layout.fillWidth: true }
                }

                Rectangle { Layout.fillWidth: true; height: 1; color: Theme.separator }

                ListView {
                    id: offlineList

                    Layout.fillWidth: true
                    Layout.fillHeight: true

                    clip: true

                    model: root.offlinePeers

                    delegate: DeviceDelegate {
                        required property var modelData

                        peerIndex: modelData.index
                    }
                }

                Label {
                    Layout.alignment: Qt.AlignHCenter
                    visible: offlineList.count === 0

                    text: qsTr("No devices are offline")
                    color: Theme.textMuted
                }

                Item { Layout.fillHeight: true }
            }
        }
    }

    /// One peer row. The context menu follows the old one: Send file, then a Copy submenu with
    /// every IP (with notification) plus the short name and full hostname.
    component DeviceDelegate: Rectangle {
        required property int peerIndex

        id: delegateRoot

        width: parent ? parent.width : 0
        height: Math.max(implicitHeight, Theme.spacingUnit * 5)

        radius: Theme.controlRadius
        color: mouseArea.containsMouse ? Theme.controlHover : "transparent"

        RowLayout {
            anchors.fill: parent
            anchors.leftMargin: Theme.spacingUnit
            anchors.rightMargin: Theme.spacingUnit

            spacing: Theme.spacingUnit

            Label {
                Layout.fillWidth: true

                text: deviceName(delegateRoot.peerIndex)
                elide: Text.ElideRight

                color: Theme.textPrimary
            }

            Label {
                Layout.preferredWidth: 130

                horizontalAlignment: Text.AlignRight

                text: deviceIp(delegateRoot.peerIndex)
                elide: Text.ElideRight

                color: Theme.textSecondary
            }
        }

        MouseArea {
            id: mouseArea

            anchors.fill: parent
            hoverEnabled: true

            acceptedButtons: Qt.LeftButton | Qt.RightButton

            onClicked: (mouse) => {
                if (mouse.button === Qt.RightButton)
                    deviceMenu.popup(mouse);
            }
        }

        Menu {
            id: deviceMenu

            MenuItem {
                text: qsTr("Send file")

                onTriggered: deviceAdapter.sendFile(delegateRoot.peerIndex)
            }

            MenuSeparator {}

            Menu {
                id: copyMenu

                title: qsTr("Copy")

                // Every IP the peer has, each with a notification like the widget did.
                Repeater {
                    model: ipCount(delegateRoot.peerIndex)

                    MenuItem {
                        text: ipAt(delegateRoot.peerIndex, index)

                        onTriggered: deviceAdapter.copyToClipboard(
                            delegateRoot.peerIndex, ipAt(delegateRoot.peerIndex, index), true)
                    }
                }

                // The short name itself.
                MenuItem {
                    text: deviceName(delegateRoot.peerIndex)

                    onTriggered: deviceAdapter.copyToClipboard(
                        delegateRoot.peerIndex, deviceName(delegateRoot.peerIndex), false)
                }

                // The full hostname, when it differs from the short name.
                MenuItem {
                    visible: fullName(delegateRoot.peerIndex).length > 0 &&
                             fullName(delegateRoot.peerIndex) !== deviceName(delegateRoot.peerIndex)

                    text: fullName(delegateRoot.peerIndex)

                    onTriggered: deviceAdapter.copyToClipboard(
                        delegateRoot.peerIndex, fullName(delegateRoot.peerIndex), false)
                }
            }
        }

        /// Reads one role out of the flat devices model. The adapter only exposes the first IP as
        /// a role, so the full list and the extra names are looked up here.
        function deviceName(peerIndex) {
            const m = deviceAdapter.devices;

            return String(m.data(m.index(peerIndex, 0), root.roleDisplayName)); // DisplayNameRole
        }

        function deviceIp(peerIndex) {
            const m = deviceAdapter.devices;

            return String(m.data(m.index(peerIndex, 0), root.roleIpAddress)); // IpAddressRole
        }

        /// The peer's tailscale IPs, as the old context menu listed them.
        function ipCount(peerIndex) {
            return deviceAdapter.ipCountForPeer(peerIndex);
        }

        function ipAt(peerIndex, i) {
            return deviceAdapter.ipForPeer(peerIndex, i);
        }

        /// The peer's short name and full hostname for the copy menu.
        function fullName(peerIndex) {
            return deviceAdapter.fullHostnameForPeer(peerIndex);
        }
    }
}
