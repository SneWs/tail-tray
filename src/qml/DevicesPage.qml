import QtQuick
import QtQuick.Controls.Basic
import "qrc:/qml/controls"
import QtQuick.Layouts

/// The tailnet's peers, grouped into Online and Offline cards. Replaces tabDevices +
/// DevicesTabUiManager: the QTreeWidget is now two filter models from QmlDeviceAdapter (one per
/// online state), so the grouping is reactive instead of a JS array rebuilt on devicesChanged, and
/// the context menu's Send file / Copy actions are invokables on the adapter.
Item {
    id: root

    RowLayout {
        anchors.fill: parent
        anchors.margins: Theme.pagePadding

        spacing: Theme.spacingDouble

        // ------------------------------------------------------------------ Online card
        Card {
            Layout.fillWidth: true
            Layout.fillHeight: true

            ColumnLayout {
                anchors.fill: parent
                anchors.margins: Theme.spacingUnit

                spacing: Theme.spacingHalf

                // The card header, shared by both cards.
                DeviceCardHeader {
                    Layout.fillWidth: true

                    dotColor: Theme.onlineDot
                    titleText: qsTr("Online")
                }

                Rectangle { Layout.fillWidth: true; height: 1; color: Theme.separator }

                ListView {
                    id: onlineList

                    Layout.fillWidth: true
                    Layout.fillHeight: true

                    clip: true

                    model: deviceAdapter.onlineDevices

                    delegate: DeviceDelegate {
                    }

                    // Empty state inside the list, so it never pushes the rows around.
                    Label {
                        anchors.centerIn: parent

                        visible: onlineList.count === 0
                        text: qsTr("No devices are online")

                        color: Theme.textMuted
                    }
                }
            }
        }

        // ------------------------------------------------------------------ Offline card
        Card {
            Layout.fillWidth: true
            Layout.fillHeight: true

            ColumnLayout {
                anchors.fill: parent
                anchors.margins: Theme.spacingUnit

                spacing: Theme.spacingHalf

                DeviceCardHeader {
                    Layout.fillWidth: true

                    dotColor: Theme.offlineDot
                    titleText: qsTr("Offline")
                }

                Rectangle { Layout.fillWidth: true; height: 1; color: Theme.separator }

                ListView {
                    id: offlineList

                    Layout.fillWidth: true
                    Layout.fillHeight: true

                    clip: true

                    model: deviceAdapter.offlineDevices

                    delegate: DeviceDelegate {
                    }

                    Label {
                        anchors.centerIn: parent

                        visible: offlineList.count === 0
                        text: qsTr("No devices are offline")

                        color: Theme.textMuted
                    }
                }
            }
        }
    }

    /// One card header: the status dot, the title and a count badge.
    component DeviceCardHeader: RowLayout {
        property color dotColor
        property string titleText

        spacing: Theme.spacingUnit

        Rectangle {
            width: 10
            height: 10

            radius: Theme.cardRadius / 2

            color: dotColor
        }

        Label {
            text: titleText
            font.bold: true

            color: Theme.textPrimary
        }

        Item { Layout.fillWidth: true }
    }

    /// One peer row. The context menu follows the old one: Send file, then a Copy submenu with
    /// every IP (with notification) plus the short name and full hostname. The row reads its
    /// display name and IP straight from the model roles; only the extra context-menu data goes
    /// through adapter invokables.
    component DeviceDelegate: Rectangle {
        required property int peerIndex
        required property string displayName
        required property string ipAddress

        id: delegateRoot

        width: parent ? parent.width : 0
        height: Math.max(implicitHeight, Theme.listRowHeight)

        radius: Theme.controlRadius
        color: mouseArea.containsPressed ? Theme.rowPressed : (mouseArea.containsMouse ? Theme.rowHover : "transparent")

        RowLayout {
            anchors.fill: parent
            anchors.leftMargin: Theme.spacingUnit
            anchors.rightMargin: Theme.spacingUnit

            spacing: Theme.spacingUnit

            Label {
                Layout.fillWidth: true

                text: delegateRoot.displayName
                elide: Text.ElideRight

                color: Theme.textPrimary
            }

            Label {
                Layout.preferredWidth: 130

                horizontalAlignment: Text.AlignRight

                text: delegateRoot.ipAddress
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
                    model: deviceAdapter.ipCountForPeer(delegateRoot.peerIndex)

                    MenuItem {
                        text: deviceAdapter.ipForPeer(delegateRoot.peerIndex, index)

                        onTriggered: deviceAdapter.copyToClipboard(
                            delegateRoot.peerIndex, deviceAdapter.ipForPeer(delegateRoot.peerIndex, index), true)
                    }
                }

                // The short name itself.
                MenuItem {
                    text: delegateRoot.displayName

                    onTriggered: deviceAdapter.copyToClipboard(
                        delegateRoot.peerIndex, delegateRoot.displayName, false)
                }

                // The full hostname, when it differs from the short name.
                MenuItem {
                    readonly property string fullName: deviceAdapter.fullHostnameForPeer(delegateRoot.peerIndex)

                    visible: fullName.length > 0 && fullName !== delegateRoot.displayName

                    text: fullName

                    onTriggered: deviceAdapter.copyToClipboard(
                        delegateRoot.peerIndex, fullName, false)
                }
            }
        }
    }
}