import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

/// The settings rows. Replaces tabSettings: every control writes straight into QmlSettingsAdapter,
/// which lands in TailSettings; MainWindow::syncSettingsFromUi() reads them back on Close.
///
/// The row layout follows the widget: a bold section title column next to the controls, so the
/// grouping stays readable.
ScrollView {
    id: root

    clip: true

    ScrollBar.vertical.policy: ScrollBar.AsNeeded

    ColumnLayout {
        width: root.availableWidth
        spacing: Theme.spacingDouble + Theme.spacingUnit

        // ------------------------------------------------------------------ General
        SectionRow {
            title: qsTr("General")

            ColumnLayout {
                Layout.fillWidth: true
                spacing: Theme.spacingUnit

                CheckBoxRow {
                    text: qsTr("Allow incoming connections")
                    checked: settingsAdapter.allowIncomingConnections

                    onCheckedChanged: settingsAdapter.allowIncomingConnections = checked
                }

                RowLayout {
                    spacing: Theme.spacingUnit

                    CheckBoxRow {
                        text: qsTr("Use Tailscale DNS settings")
                        checked: settingsAdapter.useTailscaleDns

                        onCheckedChanged: settingsAdapter.useTailscaleDns = checked
                    }

                    Item {
                        Layout.fillWidth: true
                    }

                    Button {
                        text: qsTr("Manage...")

                        onClicked: appAdapter.showDnsSettingsDialog()
                    }
                }

                CheckBoxRow {
                    text: qsTr("Accept routes advertised by other Tailscale nodes")

                    // The tooltip explained what the option is for, as chkAcceptRoutes did.
                    ToolTip.text: qsTr("Route traffic according to your network's rules. Some networks requires this to access IP addresses that don't start with 100.x.y.z.")
                    ToolTip.visible: hovered

                    checked: settingsAdapter.acceptRoutes

                    onCheckedChanged: settingsAdapter.acceptRoutes = checked
                }

                CheckBoxRow {
                    text: qsTr("Start on Login")
                    checked: settingsAdapter.startOnLogin

                    onCheckedChanged: settingsAdapter.startOnLogin = checked
                }
            }
        }

        // ------------------------------------------------------------------ Subnet Router
        SectionRow {
            title: qsTr("Subnet Router")

            RowLayout {
                spacing: Theme.spacingUnit

                Label {
                    text: settingsAdapter.advertisedRouteCount > 0 ? qsTr("Advertising %1 routes").arg(settingsAdapter.advertisedRouteCount) : qsTr("No routes advertised")

                    color: Theme.textSecondary
                }

                Item {
                    Layout.fillWidth: true
                }

                Button {
                    text: qsTr("Manage...")

                    onClicked: appAdapter.showAdvertiseRoutesDialog()
                }
            }
        }

        // ------------------------------------------------------------------ Auto Update (Windows only)
        SectionRow {
            title: qsTr("Auto Update")

            visible: settingsAdapter.windowsBuild

            CheckBoxRow {
                text: qsTr("Auto Update Tailscale")
                checked: settingsAdapter.autoUpdateTailscale

                onCheckedChanged: settingsAdapter.autoUpdateTailscale = checked
            }
        }

        // ------------------------------------------------------------------ Exit node
        SectionRow {
            title: qsTr("Exit node")

            ColumnLayout {
                Layout.fillWidth: true
                spacing: Theme.spacingUnit

                CheckBoxRow {
                    text: qsTr("Run as exit node")

                    ToolTip.text: qsTr("Allows this machine to act as a gateway for your network. Other devices can then opt-in to routing all their traffic through it. Exit nodes must be approved in the admin console.")
                    ToolTip.visible: hovered

                    checked: settingsAdapter.advertiseAsExitNode

                    onCheckedChanged: settingsAdapter.advertiseAsExitNode = checked
                }

                CheckBoxRow {
                    text: qsTr("Allow local network access")

                    ToolTip.text: qsTr("Allows direct access to the local network when routing traffic via an exit node.")
                    ToolTip.visible: hovered

                    checked: settingsAdapter.exitNodeAllowLanAccess

                    onCheckedChanged: settingsAdapter.exitNodeAllowLanAccess = checked
                }
            }
        }

        // ------------------------------------------------------------------ Tailnet Lock (disabled, as the widget had it)
        SectionRow {
            title: qsTr("Tailnet Lock")

            RowLayout {
                spacing: Theme.spacingUnit

                Label {
                    text: qsTr("Not enabled")

                    color: Theme.textMuted
                }

                Item {
                    Layout.fillWidth: true
                }

                Button {
                    text: qsTr("Manage...")
                    enabled: false
                }
            }
        }

        // ------------------------------------------------------------------ Tail Drive (only when compiled in)
        SectionRow {
            title: qsTr("Tail Drive")

            visible: appAdapter.tailDriveAvailable

            CheckBoxRow {
                text: qsTr("Use Tail drive from this machine")

                ToolTip.text: qsTr("Taildrive lets you persistently share folders with other users and devices on your Tailscale network.")
                ToolTip.visible: hovered

                checked: settingsAdapter.tailDriveEnabled

                onCheckedChanged: settingsAdapter.tailDriveEnabled = checked
            }
        }

        // ------------------------------------------------------------------ Tail Drop
        SectionRow {
            title: qsTr("Tail Drop")

            ColumnLayout {
                Layout.fillWidth: true
                spacing: Theme.spacingUnit

                Label {
                    text: qsTr("Default file save location for files shared from other devices")

                    color: Theme.textSecondary
                }

                PathRow {
                    pathText: settingsAdapter.tailFilesDefaultSavePath

                    onPathPicked: path => {
                        settingsAdapter.tailFilesDefaultSavePath = path;

                        // The widget restarted the receiver right away, as
                        // onShowTailFileSaveLocationPicker did.
                        appAdapter.startListeningForIncomingFiles();
                    }

                    onPathChanged: path => settingsAdapter.tailFilesDefaultSavePath = path
                }
            }
        }

        // ------------------------------------------------------------------ Tail scripts
        SectionRow {
            title: qsTr("Tail scripts")

            ColumnLayout {
                Layout.fillWidth: true
                spacing: Theme.spacingUnit

                Label {
                    text: qsTr("Default file save location for script files")

                    color: Theme.textSecondary
                }

                PathRow {
                    pathText: settingsAdapter.tailScriptFilesSavePath

                    onPathPicked: path => {
                        settingsAdapter.tailScriptFilesSavePath = path;
                        appAdapter.startListeningForIncomingFiles();
                    }

                    onPathChanged: path => settingsAdapter.tailScriptFilesSavePath = path
                }
            }
        }

        Item {
            Layout.fillHeight: true
        }
    }

    // ------------------------------------------------------------------ Inline components

    /// A settings section: bold title column on the left, content on the right. The widget UI had
    /// the same bold-label + controls grouping.
    component SectionRow: RowLayout {
        property string title

        Layout.fillWidth: true
        spacing: Theme.spacingDouble

        Label {
            Layout.minimumWidth: 140
            Layout.maximumWidth: 140

            text: title
            font.bold: true

            color: Theme.textPrimary
        }

        default property alias content: contentColumn.data

        ColumnLayout {
            id: contentColumn

            Layout.fillWidth: true
            spacing: Theme.spacingUnit
        }
    }

    /// A checkbox row with the label to its right, as chkAllowIncomingCnx & co. were laid out.
    component CheckBoxRow: RowLayout {
        property string text
        property bool checked

        Layout.fillWidth: true
        spacing: Theme.spacingUnit

        CheckBox {
            id: checkBox

            checked: parent.checked

            onToggled: parent.checked = checked
        }

        Label {
            Layout.fillWidth: true

            text: parent.text
            color: Theme.textPrimary

            MouseArea {
                anchors.fill: parent

                onClicked: checkBox.toggle()
            }
        }
    }

    /// A path field with a "..." picker button, as the tail drop / scripts rows were laid out.
    component PathRow: RowLayout {
        property string pathText

        signal pathPicked(string path)
        signal pathChanged(string path)

        Layout.fillWidth: true
        spacing: Theme.spacingHalf

        TextField {
            id: pathField

            Layout.fillWidth: true

            text: parent.pathText

            onTextChanged: parent.pathChanged(text)
        }

        Button {
            Layout.maximumWidth: 42

            text: qsTr("...")

            onClicked: {
                const picked = appAdapter.selectFolder(qsTr("Select folder"), pathField.text);
                if (picked.length > 0) {
                    pathField.text = picked;
                    parent.pathPicked(picked);
                }
            }
        }
    }
}
