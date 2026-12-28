import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

/// The window content. Replaces the QTabWidget: a pill/segment tab bar on top, one page per tab
/// in a StackLayout below and the Close button where btnSettingsClose used to be.
///
/// Tab switching is driven by `tabController.currentTab` from the widget side (the tray menu and
/// login flow open specific tabs), so pages never own the navigation.
Rectangle {
    id: root

    color: Theme.windowBackground

    readonly property int tabBarHeight: 48
    readonly property int closeButtonWidth: 100

    // The pages, in tab order. Account is always available; the rest follow the connection state
    // exactly like the disabled tabs did.
    property var pageEntries: [{
            "name": "account",
            "title": qsTr("Account"),
            "icon": "user-offline"
        }, {
            "name": "settings",
            "title": qsTr("Settings"),
            "icon": "preferences-system-network"
        }, {
            "name": "tailDrive",
            "title": qsTr("Tail Drive"),
            "icon": "drive-removable-media"
        }, {
            "name": "devices",
            "title": qsTr("Devices"),
            "icon": "network-server"
        }, {
            "name": "networkStatus",
            "title": qsTr("Network Status"),
            "icon": "network-wired"
        }, {
            "name": "uiSettings",
            "title": qsTr("UI Settings"),
            "icon": "preferences-other"
        }, {
            "name": "about",
            "title": qsTr("About"),
            "icon": "help-about"
        }]

    /// Tab names that only exist / are clickable while connected.
    readonly property var connectedOnlyTabs: ["settings", "tailDrive", "devices", "networkStatus"]

    /// Tab names that are only reachable when tail drive is compiled in.
    readonly property var tailDriveOnlyTabs: ["tailDrive"]

    /// True when the tab can be opened right now.
    function isTabEnabled(entry) {
        if (entry.name === "account" || entry.name === "uiSettings" || entry.name === "about")
            return true;
        if (tailDriveOnlyTabs.indexOf(entry.name) !== -1 && !appAdapter.tailDriveAvailable)
            return false;
        if (connectedOnlyTabs.indexOf(entry.name) !== -1)
            return appAdapter.connected;
        return true;
    }

    /// Keeps the current tab valid: when it becomes unavailable (disconnected, tail drive off),
    /// fall back to Account like the widget's jump-to-index-0 did.
    function ensureValidTab() {
        if (isTabEnabled({
                "name": tabController.currentTab
            }))
            return;
        tabController.currentTab = "account";
    }

    ColumnLayout {
        anchors.fill: parent
        spacing: 0

        // ------------------------------------------------------------------ Tab bar
        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: root.tabBarHeight

            color: Theme.cardBackground
            border.color: Theme.separator
            border.width: 1

            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: Theme.pagePadding
                anchors.rightMargin: Theme.pagePadding
                spacing: 2

                Repeater {
                    model: root.pageEntries

                    delegate: TabButton {
                        required property var modelData

                        text: modelData.title
                        enabled: root.isTabEnabled(modelData)
                        checked: tabController.currentTab === modelData.name

                        onClicked: tabController.currentTab = modelData.name
                    }
                }

                Item {
                    Layout.fillWidth: true
                }
            }
        }

        // ------------------------------------------------------------------ Pages
        StackLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true

            currentIndex: {
                for (var i = 0; i < root.pageEntries.length; ++i) {
                    if (root.pageEntries[i].name === tabController.currentTab)
                        return i;
                }
                return 0;
            }

            // Account is always present, so it can be a direct child.
            AccountPage {
            }

            // The optional pages are Loader-backed so the DAVFS-only adapter and its page do not
            // exist at all when tail drive is missing. The rest are plain children since the
            // adapters behind them always exist; the loaders keep StackLayout indices aligned.
            Loader {
                sourceComponent: settingsLoader
            }
            Loader {
                sourceComponent: tailDriveLoader
            }
            DevicesPage {
            }
            NetworkStatusPage {
            }
            UiSettingsPage {
            }
            AboutPage {
            }

            Component {
                id: settingsLoader
                SettingsPage {
                }
            }
            Component {
                id: tailDriveLoader
                TailDrivePage {
                }
            }
        }

        // ------------------------------------------------------------------ Close row
        Item {
            Layout.fillWidth: true
            Layout.preferredHeight: Theme.spacingDouble + Theme.closeButtonWidth

            Button {
                id: closeButton

                width: root.closeButtonWidth
                anchors.right: parent.right
                anchors.rightMargin: Theme.pagePadding
                anchors.verticalCenter: parent.verticalCenter

                text: qsTr("Close")

                onClicked: tabController.requestClose()
            }
        }
    }

    Connections {
        target: tabController

        function onCurrentTabChanged() {
            root.ensureValidTab();
        }
    }

    Connections {
        target: appAdapter

        function onConnectionChanged() {
            root.ensureValidTab();
        }
    }

    Component.onCompleted: Qt.callLater(root.ensureValidTab)
}
