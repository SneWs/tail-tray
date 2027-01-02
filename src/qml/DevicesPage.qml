import QtQuick
import QtQuick.Controls.Basic
import "qrc:/qml/controls"
import QtQuick.Layouts

/// The tailnet's peers, grouped into Online and Offline cards stacked vertically. Replaces
/// tabDevices + DevicesTabUiManager: the QTreeWidget is now two filter models from QmlDeviceAdapter
/// (one per online state), so the grouping is reactive instead of a JS array rebuilt on
/// devicesChanged. Each row carries a "..." button that opens the same actions the old right-click
/// context menu had (Send file, Copy …); right-clicking a row opens it too.
ScrollView {
    id: root

    clip: true

    ScrollBar.vertical.policy: ScrollBar.AsNeeded

    ColumnLayout {
        x: Theme.pagePadding
        y: Theme.pagePadding

        width: root.availableWidth - Theme.pagePadding * 2

        spacing: Theme.spacingUnit

        // ------------------------------------------------------------------ Online card
        Card {
            id: onlineCard

            Layout.fillWidth: true

            // The content layout is anchored with margins, and a layout's implicit size does not
            // know about its own anchors.margins — without this the card comes out a margin pair
            // too short and clips its last row.
            readonly property int cardMargin: Theme.spacingUnit

            implicitHeight: onlineCardContent.implicitHeight + cardMargin * 2 + border.width * 2

            ColumnLayout {
                id: onlineCardContent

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

                    // Size to the rows instead of stretching, so a short list does not leave dead
                    // space and a long one is cut by the page's scrollbar. Device rows are single
                    // line, so the height is exactly count * row height; the floor keeps the
                    // empty-state label visible when there are no rows. A ColumnLayout sizes a
                    // child by its implicit height, so drive that (not `height`) — and keep the
                    // actual height in sync with it.
                    Layout.preferredHeight: Math.max(count * Theme.listRowHeight, Theme.spacingUnit * 5)
                    Layout.minimumHeight: Layout.preferredHeight
                    Layout.maximumHeight: Layout.preferredHeight

                    height: Layout.preferredHeight

                    boundsBehavior: Flickable.StopAtBounds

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
            id: offlineCard

            Layout.fillWidth: true

            // See onlineCard above for why the implicit height is compensated.
            readonly property int cardMargin: Theme.spacingUnit

            implicitHeight: offlineCardContent.implicitHeight + cardMargin * 2 + border.width * 2

            ColumnLayout {
                id: offlineCardContent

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

                    // See onlineList above for why the height is driven through the layout.
                    Layout.preferredHeight: Math.max(count * Theme.listRowHeight, Theme.spacingUnit * 5)
                    Layout.minimumHeight: Layout.preferredHeight
                    Layout.maximumHeight: Layout.preferredHeight

                    height: Layout.preferredHeight

                    boundsBehavior: Flickable.StopAtBounds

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

        Item {
            Layout.fillHeight: true
            Layout.minimumHeight: Theme.spacingUnit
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

    /// One peer row. The "..." button (and a right-click on the row) opens the menu with the
    /// actions the old context menu had: Send file, then a Copy submenu with every IP (with
    /// notification) plus the short name and full hostname. The row reads its display name and IP
    /// straight from the model roles; only the extra menu data goes through adapter invokables.
    component DeviceDelegate: Rectangle {
        required property int peerIndex
        required property string displayName
        required property string ipAddress

        id: delegateRoot

        width: parent ? parent.width : 0
        height: Math.max(implicitHeight, Theme.listRowHeight)

        radius: Theme.controlRadius
        color: mouseArea.containsPressed ? Theme.rowPressed : (mouseArea.containsMouse ? Theme.rowHover : "transparent")

        // The right-click handler sits below the row's content so the "..." button on top still
        // receives left clicks; it only acts on the right button.
        MouseArea {
            id: mouseArea

            anchors.fill: parent
            hoverEnabled: true

            acceptedButtons: Qt.RightButton

            onClicked: (mouse) => {
                if (mouse.button === Qt.RightButton)
                    deviceMenu.popup(mouse);
            }
        }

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

            // The actions button, replacing the context menu in this layout. It is kept small
            // and square so it reads as a row control rather than a full-width button. The
            // horizontal padding is dropped so the glyph fits in the 28px square.
            Button {
                id: rowButton

                Layout.preferredWidth: Theme.controlHeight
                Layout.preferredHeight: Theme.controlHeight

                horizontalPadding: 0

                text: qsTr("…")

                font.pixelSize: 16

                onClicked: deviceMenu.popup(rowButton)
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