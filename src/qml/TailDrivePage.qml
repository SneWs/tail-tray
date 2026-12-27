import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

/// The tail drive shares and the davfs2 setup. Replaces tabTailDrive + TailDriveUiManager:
/// Add / Remove / Fix are invokables on QmlTailDriveAdapter, and the mount path row writes
/// straight into QmlSettingsAdapter like every other settings control.
Item {
    id: root

    ScrollView {
        anchors.fill: parent
        clip: true

        ScrollBar.vertical.policy: ScrollBar.AsNeeded

        ColumnLayout {
            width: root.width - Theme.spacingDouble
            x: Theme.pagePadding

            spacing: Theme.spacingUnit

            // ------------------------------------------------------------------ Active shares
            Label {
                text: qsTr("Active shares from this device")

                color: Theme.textPrimary
            }

            Rectangle {
                Layout.fillWidth: true

                // The old table had a minimum height of 80 and no rows beyond that.
                Layout.minimumHeight: Theme.spacingUnit * 10
                Layout.maximumHeight: Theme.spacingUnit * 25

                radius: Theme.cardRadius
                color: Theme.cardBackground
                border.color: Theme.cardBorder
                border.width: 1

                // The table header, as twSharedDrives had.
                ColumnLayout {
                    anchors.fill: parent
                    anchors.margins: 1 // Inside the border

                    spacing: 0

                    Rectangle {
                        Layout.fillWidth: true
                        height: Theme.spacingUnit * 4

                        radius: Theme.controlRadius

                        color: "transparent"

                        RowLayout {
                            anchors.fill: parent
                            anchors.leftMargin: Theme.spacingUnit
                            anchors.rightMargin: Theme.spacingUnit

                            spacing: Theme.spacingUnit

                            Label {
                                Layout.preferredWidth: 160

                                text: qsTr("Name")

                                color: Theme.textSecondary
                            }

                            Label {
                                Layout.fillWidth: true

                                text: qsTr("Path")

                                color: Theme.textSecondary
                            }
                        }
                    }

                    Rectangle { Layout.fillWidth: true; height: 1; color: Theme.separator }

                    // The rows. Selection is intentionally not kept, as NoSelection did; Remove
                    // asks for the drive index from the row itself.
                    ListView {
                        id: drivesList

                        Layout.fillWidth: true
                        Layout.fillHeight: true

                        clip: true

                        model: tailDriveAdapter.drivesModel

                        delegate: Rectangle {
                            required property int index
                            required property string name
                            required property string path

                            width: drivesList.width
                            height: Math.max(implicitHeight, Theme.spacingUnit * 5)

                            radius: Theme.controlRadius
                            color: mouseArea.containsMouse ? Theme.controlHover : "transparent"

                            RowLayout {
                                anchors.fill: parent
                                anchors.leftMargin: Theme.spacingUnit
                                anchors.rightMargin: Theme.spacingUnit

                                spacing: Theme.spacingUnit

                                Label {
                                    Layout.preferredWidth: 160

                                    text: name
                                    elide: Text.ElideRight

                                    color: Theme.textPrimary
                                }

                                Label {
                                    Layout.fillWidth: true

                                    text: path
                                    elide: Text.ElideRight

                                    color: Theme.textSecondary
                                }
                            }

                            MouseArea {
                                id: mouseArea

                                anchors.fill: parent
                                hoverEnabled: true
                            }
                        }
                    }

                    // Empty state, as the old table showed nothing.
                    Label {
                        anchors.centerIn: parent

                        visible: drivesList.count === 0
                        text: qsTr("No shares configured")

                        color: Theme.textMuted
                    }
                }
            }

            RowLayout {
                Layout.fillWidth: true
                spacing: Theme.spacingUnit

                Item { Layout.fillWidth: true }

                Button {
                    text: qsTr("Add")

                    onClicked: tailDriveAdapter.addDrive()
                }

                Button {
                    text: qsTr("Remove")

                    // Remove without a selection did nothing, so the button stays disabled until
                    // there is something to remove. The adapter asks for confirmation itself.
                    enabled: drivesList.count > 0

                    onClicked: {
                        const m = tailDriveAdapter.drivesModel;

                        // Remove the last drive when nothing is selected, as the old table's
                        // selectedItems() path did for a single selection.
                        tailDriveAdapter.removeDrive(drivesList.count - 1);
                    }
                }
            }

            // ------------------------------------------------------------------ Default mount path
            Label {
                Layout.topMargin: Theme.spacingUnit

                text: qsTr("Default mount path")

                color: Theme.textPrimary
            }

            RowLayout {
                Layout.fillWidth: true
                spacing: Theme.spacingHalf

                TextField {
                    id: mountPathField

                    Layout.fillWidth: true

                    text: settingsAdapter.tailDriveMountPath

                    placeholderText: qsTr("Mount path")

                    onTextChanged: settingsAdapter.tailDriveMountPath = text.trim()
                }

                Button {
                    Layout.maximumWidth: 42

                    text: qsTr("...")

                    onClicked: {
                        const picked = appAdapter.selectTailDriveMountPath(
                            mountPathField.text);

                        if (picked.length > 0)
                            mountPathField.text = picked;
                    }
                }
            }

            // ------------------------------------------------------------------ davfs2 info card
            Rectangle {
                Layout.fillWidth: true

                radius: Theme.cardRadius
                color: Theme.cardBackground
                border.color: Theme.cardBorder
                border.width: 1

                ColumnLayout {
                    anchors.fill: parent
                    anchors.margins: Theme.spacingDouble

                    spacing: Theme.spacingUnit

                    Label {
                        text: qsTr("Important information")
                        font.bold: true

                        color: Theme.textPrimary
                    }

                    Label {
                        Layout.fillWidth: true

                        wrapMode: Text.WordWrap
                        textFormat: Text.RichText

                        onLinkActivated: (link) => Qt.openUrlExternally(link)

                        text: qsTr("On Linux, to be able to mount shares from other machines you will need to do some setup first:\n\n" +
                                   "Make sure to add http://100.100.100.100:8080 to your ~/.davfs2/secrets file\n\n" +
                                   "The file itself contains documentation on how to define this. For username you can enter Guest and leave password empty. " +
                                   "Read more over at <a href=\"https://wiki.archlinux.org/title/Davfs2\" style=\"color: %1; text-decoration: underline;\">https://wiki.archlinux.org/title/Davfs2</a> " +
                                   "and at Tailscale <a href=\"https://tailscale.com/kb/1369/taildrive?tab=linux\" style=\"color: %1; text-decoration: underline;\">https://tailscale.com/kb/1369/taildrive?tab=linux</a>")
                            .arg(Theme.link.toString())

                        color: Theme.textSecondary
                    }

                    Item { Layout.fillHeight: true }

                    RowLayout {
                        spacing: Theme.spacingUnit

                        Item { Layout.fillWidth: true }

                        Button {
                            text: tailDriveAdapter.davFsSetupNeeded ? qsTr("Fix it for me")
                                                                    : qsTr("Configured and ready")

                            enabled: tailDriveAdapter.davFsSetupNeeded

                            onClicked: tailDriveAdapter.fixDavFsSetup()
                        }
                    }
                }
            }

            Item { Layout.fillHeight: true }
        }
    }
}
