import QtQuick
import QtQuick.Controls.Basic
import "qrc:/qml/controls"
import QtQuick.Layouts

/// The settings rows. Replaces tabSettings: every control writes straight into QmlSettingsAdapter,
/// which lands in TailSettings; MainWindow::syncSettingsFromUi() reads them back on Close.
///
/// Each section is a card with the section title as its header, so the grouping stays readable
/// without the fixed-width label column the widget UI needed.
ScrollView {
    id: root

    clip: true

    ScrollBar.vertical.policy: ScrollBar.AsNeeded

    ColumnLayout {
        x: Theme.pagePadding
        y: Theme.pagePadding

        width: root.availableWidth - Theme.pagePadding * 2

        spacing: Theme.spacingUnit

        // ------------------------------------------------------------------ General
        SettingsSection {
            Layout.fillWidth: true

            titleText: qsTr("General")

            HoverTip {
                text: qsTr("Lets other devices on your tailnet reach this machine directly.")

                CheckBoxRow {
                    text: qsTr("Allow incoming connections")
                    checked: settingsAdapter.allowIncomingConnections

                    onCheckedChanged:

                        if (settingsAdapter.allowIncomingConnections !== checked)

                            settingsAdapter.allowIncomingConnections = checked
                }
            }

            RowLayout {
                spacing: Theme.spacingUnit

                HoverTip {
                    text: qsTr("Uses the DNS servers and search domains configured in your Tailscale admin console instead of the system's.")

                    CheckBoxRow {
                        text: qsTr("Use Tailscale DNS settings")
                        checked: settingsAdapter.useTailscaleDns

                        onCheckedChanged:

                            if (settingsAdapter.useTailscaleDns !== checked)

                                settingsAdapter.useTailscaleDns = checked
                    }
                }

                Item {
                    Layout.fillWidth: true
                }

                Button {
                    text: qsTr("Manage...")

                    onClicked: appAdapter.showDnsSettingsDialog()
                }
            }

            HoverTip {
                // The tooltip explained what the option is for, as chkAcceptRoutes did.
                text: qsTr("Route traffic according to your network's rules. Some networks requires this to access IP addresses that don't start with 100.x.y.z.")

                CheckBoxRow {
                    text: qsTr("Accept routes advertised by other Tailscale nodes")

                    checked: settingsAdapter.acceptRoutes

                    onCheckedChanged:

                        if (settingsAdapter.acceptRoutes !== checked)

                            settingsAdapter.acceptRoutes = checked
                }
            }

            HoverTip {
                text: qsTr("Starts Tailscale automatically when you log in.")

                CheckBoxRow {
                    text: qsTr("Start on Login")
                    checked: settingsAdapter.startOnLogin

                    onCheckedChanged:

                        if (settingsAdapter.startOnLogin !== checked)

                            settingsAdapter.startOnLogin = checked
                }
            }
        }

        // ------------------------------------------------------------------ Subnet Router
        SettingsSection {
            Layout.fillWidth: true

            titleText: qsTr("Subnet Router")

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
        SettingsSection {
            Layout.fillWidth: true

            titleText: qsTr("Auto Update")

            visible: settingsAdapter.windowsBuild

            HoverTip {
                text: qsTr("Keeps Tailscale up to date automatically in the background.")

                CheckBoxRow {
                    text: qsTr("Auto Update Tailscale")
                    checked: settingsAdapter.autoUpdateTailscale

                    onCheckedChanged:

                        if (settingsAdapter.autoUpdateTailscale !== checked)

                            settingsAdapter.autoUpdateTailscale = checked
                }
            }
        }

        // ------------------------------------------------------------------ Exit node
        SettingsSection {
            Layout.fillWidth: true

            titleText: qsTr("Exit node")

            HoverTip {
                text: qsTr("Allows this machine to act as a gateway for your network. Other devices can then opt-in to routing all their traffic through it. Exit nodes must be approved in the admin console.")

                CheckBoxRow {
                    text: qsTr("Run as exit node")

                    checked: settingsAdapter.advertiseAsExitNode

                    onCheckedChanged:

                        if (settingsAdapter.advertiseAsExitNode !== checked)

                            settingsAdapter.advertiseAsExitNode = checked
                }
            }

            HoverTip {
                text: qsTr("Allows direct access to the local network when routing traffic via an exit node.")

                CheckBoxRow {
                    text: qsTr("Allow local network access")

                    checked: settingsAdapter.exitNodeAllowLanAccess

                    onCheckedChanged:

                        if (settingsAdapter.exitNodeAllowLanAccess !== checked)

                            settingsAdapter.exitNodeAllowLanAccess = checked
                }
            }
        }

        // ------------------------------------------------------------------ Tailnet Lock (disabled, as the widget had it)
        SettingsSection {
            Layout.fillWidth: true

            titleText: qsTr("Tailnet Lock")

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
        SettingsSection {
            Layout.fillWidth: true

            titleText: qsTr("Tail Drive")

            visible: appAdapter.tailDriveAvailable

            HoverTip {
                text: qsTr("Taildrive lets you persistently share folders with other users and devices on your Tailscale network.")

                CheckBoxRow {
                    text: qsTr("Use Tail drive from this machine")

                    checked: settingsAdapter.tailDriveEnabled

                    onCheckedChanged:

                        if (settingsAdapter.tailDriveEnabled !== checked)

                            settingsAdapter.tailDriveEnabled = checked
                }
            }
        }

        // ------------------------------------------------------------------ Tail Drop
        SettingsSection {
            Layout.fillWidth: true

            titleText: qsTr("Tail Drop")

            Label {
                Layout.fillWidth: true

                wrapMode: Text.WordWrap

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

        // ------------------------------------------------------------------ Tail scripts
        SettingsSection {
            Layout.fillWidth: true

            titleText: qsTr("Tail scripts")

            Label {
                Layout.fillWidth: true

                wrapMode: Text.WordWrap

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

        Item {
            Layout.fillHeight: true
            Layout.minimumHeight: Theme.spacingUnit
        }
    }

    // ------------------------------------------------------------------ Inline components

    /// A settings section: a card with the title as its header row, then the content below.
    component SettingsSection: Card {
        property string titleText

        default property alias content: contentColumn.data

        // The content layout is anchored with margins, and a layout's implicit size does not
        // know about its own anchors.margins — without this the card comes out one margin
        // pair too short and clips its last row.
        readonly property int sectionMargin: Theme.spacingUnit + Theme.spacingHalf

        implicitHeight: sectionContent.implicitHeight + sectionMargin * 2 + border.width * 2

        ColumnLayout {
            id: sectionContent

            anchors.fill: parent
            anchors.margins: Theme.spacingUnit + Theme.spacingHalf

            spacing: Theme.spacingUnit

            Label {
                text: titleText
                font.bold: true

                color: Theme.textPrimary
            }

            Rectangle { Layout.fillWidth: true; height: 1; color: Theme.separator }

            ColumnLayout {
                id: contentColumn

                Layout.fillWidth: true

                spacing: Theme.spacingUnit
            }
        }
    }

    /// A checkbox row with the label to its right, as chkAllowIncomingCnx & co. were laid out.
    /// The whole row is clickable. `checked` flows in from the adapter; toggling writes it back
    /// through onToggled. The binding is detached after the first user toggle so a later adapter
    /// `changed` emission cannot fight the new value.
    component CheckBoxRow: RowLayout {
        property string text
        property bool checked

        Layout.fillWidth: true
        spacing: Theme.spacingUnit

        CheckBox {
            id: checkBox

            checked: parent.checked

            onToggled: parent.checked = checkBox.checked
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

            // See TailDrivePage's mount-path button: the default horizontal padding
            // squeezes "..." out of a small square picker.
            horizontalPadding: 0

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