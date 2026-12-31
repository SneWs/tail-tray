import QtQuick
import QtQuick.Controls.Basic
import "qrc:/qml/controls"
import QtQuick.Layouts

/// The tail drive shares and the davfs2 setup. Replaces tabTailDrive + TailDriveUiManager:
/// Add / Remove / Fix are invokables on QmlTailDriveAdapter, and the mount path row writes
/// straight into QmlSettingsAdapter like every other settings control.
ScrollView {
    id: root

    clip: true

    ScrollBar.vertical.policy: ScrollBar.AsNeeded

    ColumnLayout {
        x: Theme.pagePadding
        y: Theme.pagePadding

        width: root.availableWidth - Theme.pagePadding * 2

        spacing: Theme.spacingUnit

        // ------------------------------------------------------------------ Active shares
        Card {
            Layout.fillWidth: true

            // The old table had a minimum height of 80 and no rows beyond that.
            Layout.minimumHeight: Theme.spacingUnit * 10
            Layout.maximumHeight: Theme.spacingUnit * 25

            ColumnLayout {
                anchors.fill: parent

                spacing: 0

                // The section title, inside the card like every other page's headers.
                Label {
                    Layout.leftMargin: Theme.spacingUnit
                    Layout.topMargin: Theme.spacingHalf
                    Layout.bottomMargin: Theme.spacingHalf

                    text: qsTr("Active shares from this device")
                    font.bold: true

                    color: Theme.textPrimary
                }

                // The table header, as twSharedDrives had.
                Rectangle {
                    Layout.fillWidth: true
                    height: Theme.spacingUnit * 4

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

                // The rows. Each row carries its own remove button; the adapter asks for
                // confirmation itself.
                ListView {
                    id: drivesList

                    Layout.fillWidth: true

                    // Size to the rows instead of stretching, like DevicesPage's lists do.
                    Layout.preferredHeight: Math.max(count * Theme.spacingUnit * 5, Theme.spacingUnit * 5)
                    Layout.minimumHeight: Layout.preferredHeight
                    Layout.maximumHeight: Layout.preferredHeight

                    height: Layout.preferredHeight

                    clip: true

                    model: tailDriveAdapter.drives

                    delegate: Rectangle {
                        required property int index
                        required property string name
                        required property string path

                        width: drivesList.width
                        height: Math.max(implicitHeight, Theme.spacingUnit * 5)

                        radius: Theme.controlRadius
                        color: mouseArea.containsMouse ? Theme.rowHover : "transparent"

                        // The row hover highlight. Declared before the RowLayout so the button
                        // sits above it in Z-order and receives clicks; otherwise this MouseArea
                        // would swallow every press before the button sees it.
                        MouseArea {
                            id: mouseArea

                            anchors.fill: parent
                            hoverEnabled: true
                        }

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

                            // The remove button, at the right edge of every row like a compact
                            // table's action column. The icon follows the theme; the button is kept
                            // square so it reads as a row control. The horizontal padding is dropped
                            // so the glyph fits in the 28px square, same as the device row buttons.
                            Button {
                                id: removeButton

                                Layout.preferredWidth: Theme.controlHeight
                                Layout.preferredHeight: Theme.controlHeight

                                horizontalPadding: 0

                                onClicked: tailDriveAdapter.removeDrive(index)

                                contentItem: Item {
                                    Image {
                                        anchors.centerIn: parent

                                        // Render the SVG at its display size for a sharp glyph.
                                        // sourceSize would rasterise at a fixed pixel count and then
                                        // scale, which blurs on high-DPI; width/height lets the
                                        // vector renderer pick the right resolution. cache: false
                                        // forces a re-render when the theme or DPI changes.
                                        width: 16
                                        height: 16

                                        fillMode: Image.PreserveAspectFit
                                        smooth: true
                                        cache: false

                                        source: themeAdapter.removeIconUrl
                                    }
                                }

                                // The button is borderless until hovered or pressed so it reads as a
                                // row control rather than a full button; the theme border appears on
                                // interaction. Same treatment as the device row buttons' square shape.
                                background: Rectangle {
                                    implicitWidth: 80
                                    implicitHeight: Theme.controlHeight

                                    radius: Theme.controlRadius

                                    color: removeButton.down ? Theme.controlPressed
                                         : (removeButton.hovered ? Theme.controlHover : "transparent")

                                    border.color: removeButton.enabled ? Theme.controlBorder : Qt.alpha(Theme.controlBorder, 0.5)
                                    border.width: removeButton.hovered || removeButton.down ? 1 : 0

                                    opacity: removeButton.enabled ? 1.0 : 0.55
                                }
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
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: Theme.spacingUnit

            Item {
                Layout.fillWidth: true
            }

            Button {
                text: qsTr("Add")

                onClicked: tailDriveAdapter.addDrive()
            }
        }

        // ------------------------------------------------------------------ Default mount path
        Card {
            Layout.fillWidth: true

            ColumnLayout {
                anchors.fill: parent

                spacing: Theme.spacingHalf

                // The section title, inside the card like every other page's headers.
                Label {
                    Layout.leftMargin: Theme.spacingUnit
                    Layout.topMargin: Theme.spacingHalf

                    text: qsTr("Default mount path")
                    font.bold: true

                    color: Theme.textPrimary
                }

                RowLayout {
                    Layout.fillWidth: true
                    Layout.leftMargin: Theme.spacingUnit
                    Layout.rightMargin: Theme.spacingUnit
                    Layout.bottomMargin: Theme.spacingUnit

                    spacing: Theme.spacingHalf

                    TextField {
                        id: mountPathField

                        Layout.fillWidth: true

                        text: settingsAdapter.tailDriveMountPath

                        placeholderText: qsTr("Mount path")

                        // Write through on every edit, but skip the write when trimming would not
                        // change anything, so the adapter's NOTIFY cannot feed a different value back
                        // into the binding and loop.
                        onTextChanged: {
                            const trimmed = text.trim();

                            if (trimmed !== settingsAdapter.tailDriveMountPath)
                                settingsAdapter.tailDriveMountPath = trimmed;
                        }
                    }

                    Button {
                        Layout.maximumWidth: 42

                        // The picker is a small square; the default horizontal padding would
                        // squeeze "..." out of it. Same treatment as the device row buttons.
                        horizontalPadding: 0

                        text: qsTr("...")

                        onClicked: {
                            const picked = appAdapter.selectTailDriveMountPath(mountPathField.text);
                            if (picked.length > 0)
                                mountPathField.text = picked;
                        }
                    }
                }
            }
        }

        // ------------------------------------------------------------------ davfs2 info card
        Card {
            id: infoCard

            Layout.fillWidth: true

            // The content layout is anchored with margins, and a layout's implicit size does
            // not know about its own anchors.margins — without this the card comes out a
            // margin pair too short and the button row overflows its bottom edge.
            readonly property int infoMargin: Theme.spacingDouble

            implicitHeight: infoContent.implicitHeight + infoMargin * 2 + border.width * 2

            ColumnLayout {
                id: infoContent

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

                    onLinkActivated: link => Qt.openUrlExternally(link)

                    text: qsTr("On Linux, to be able to mount shares from other machines you will need to do some setup first:\n\n" + "Make sure to add http://100.100.100.100:8080 to your ~/.davfs2/secrets file\n\n" + "The file itself contains documentation on how to define this. For username you can enter Guest and leave password empty. " + "Read more over at <a href=\"https://wiki.archlinux.org/title/Davfs2\" style=\"color: %1; text-decoration: underline;\">https://wiki.archlinux.org/title/Davfs2</a> " + "and at Tailscale <a href=\"https://tailscale.com/kb/1369/taildrive?tab=linux\" style=\"color: %1; text-decoration: underline;\">https://tailscale.com/kb/1369/taildrive?tab=linux</a>").arg(Theme.link)

                    color: Theme.textSecondary
                }

                RowLayout {
                    Layout.fillWidth: true
                    Layout.bottomMargin: Theme.spacingUnit

                    spacing: Theme.spacingUnit

                    Item {
                        Layout.fillWidth: true
                    }

                    Button {
                        text: tailDriveAdapter.davFsSetupNeeded ? qsTr("Fix it for me") : qsTr("Configured and ready")

                        enabled: tailDriveAdapter.davFsSetupNeeded

                        onClicked: tailDriveAdapter.fixDavFsSetup()
                    }
                }
            }
        }

        Item {
            Layout.fillHeight: true
            Layout.minimumHeight: Theme.spacingUnit
        }
    }
}