import QtQuick
import QtQuick.Controls.Basic
import "qrc:/qml/controls"
import QtQuick.Layouts

/// The window content. Replaces the QTabWidget: a segmented tab bar on top, one page per tab in
/// a StackLayout below and the Close button where btnSettingsClose used to be.
///
/// Tab switching is driven by `tabController.currentTab` from the widget side (the tray menu and
/// login flow open specific tabs), so pages never own the navigation.
Rectangle {
    id: root

    color: Theme.windowBackground

    readonly property int tabBarHeight: Theme.tabBarHeight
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
            "title": qsTr("Status"),
            "icon": "network-wired"
        }, {
            "name": "uiSettings",
            "title": qsTr("UI"),
            "icon": "preferences-other"
        }, {
            "name": "about",
            "title": qsTr("About"),
            "icon": "help-about"
        }]

    /// The number of tabs. The delegate width bindings read this instead of the Repeater's own
    /// count: going through the Repeater id made the width chain evaluate to zero on startup.
    readonly property int tabCount: pageEntries.length

    /// Tab names that only exist / are clickable while connected.
    readonly property var connectedOnlyTabs: ["settings", "tailDrive", "devices", "networkStatus"]

    /// Tab names that are only reachable when tail drive is compiled in.
    readonly property var tailDriveOnlyTabs: ["tailDrive"]

    /// True when the tab can be opened right now.
    function isTabEnabled(entry) {
        if (entry.name === "account" || entry.name === "uiSettings" || entry.name === "about")
            return true;
        // Tail Drive requires both: compiled in (DAVFS) AND the user has enabled it in settings.
        if (tailDriveOnlyTabs.indexOf(entry.name) !== -1
            && (!appAdapter.tailDriveAvailable || !settingsAdapter.tailDriveEnabled))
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

            // The segmented control the tabs sit on. It is centred so a narrow window keeps the
            // group together instead of squashing it against the left edge. Its width follows the
            // content up to Theme.tabWidth per tab, then shrinks the tabs so the strip always fits
            // inside the bar (the old window was as narrow as 588px with seven tabs).
            Rectangle {
                id: tabStrip

                anchors.centerIn: parent

                height: parent.height - Theme.spacingUnit
                width: Math.min(root.tabCount * (Theme.tabWidth + Theme.spacingHalf) - Theme.spacingHalf,
                                parent.width - Theme.spacingDouble)

                radius: Theme.controlRadius
                color: Theme.controlBackground
            }

            // The tabs are positioned with explicit x bindings instead of a Row: QQuickRow never
            // ran its layout pass here (every delegate stayed at x = 0 and the labels piled up
            // on top of each other), so the strip positions them by index instead.
            Item {
                id: tabRepeaterRow

                anchors.verticalCenter: parent.verticalCenter
                height: parent.height - Theme.spacingUnit * 2
                width: tabStrip.width

                x: (parent.width - width) / 2 + Theme.spacingHalf

                // Whether the tail drive tab is shown. A top-level binding so QML tracks it.
                readonly property bool showTailDrive: settingsAdapter.tailDriveEnabled

                // Number of tabs actually rendered.
                readonly property int activeTabCount: showTailDrive ? root.pageEntries.length
                                                                    : root.pageEntries.length - 1

                Repeater {
                    model: root.pageEntries

                    delegate: Rectangle {
                        required property var modelData
                        required property int index

                        // Is this the tail drive tab, and is it hidden?
                        readonly property bool isTailDrive: modelData.name === "tailDrive"
                        readonly property bool hidden: isTailDrive && !settingsAdapter.tailDriveEnabled

                        // Position among visible tabs. Tail drive is index 2; when hidden,
                        // every tab after it shifts left by one. All other tabs keep their index.
                        readonly property int visIdx: hidden ? -1
                            : (index > 2 && !tabRepeaterRow.showTailDrive) ? index - 1
                            : index

                        readonly property int count: tabRepeaterRow.activeTabCount
                        readonly property real spacingHalf: Theme.spacingHalf

                        // Each visible tab takes an equal share of the strip.
                        readonly property real tw: count > 0
                            ? (tabStrip.width - spacingHalf * (count - 1)) / count
                            : tabStrip.width

                        visible: !hidden
                        x: hidden ? 0 : visIdx * (tw + spacingHalf)
                        width: hidden ? 0 : tw
                        anchors.verticalCenter: parent.verticalCenter
                        height: parent.height

                        clip: true
                        radius: Theme.controlRadius

                        color: tabController.currentTab === modelData.name ? Theme.accent
                             : (tabMouse.pressed ? Theme.controlPressed
                                 : (tabMouse.containsMouse ? Theme.controlHover : "transparent"))

                        opacity: root.isTabEnabled(modelData) ? 1.0 : 0.45

                        Label {
                            anchors.centerIn: parent

                            text: modelData.title

                            color: tabController.currentTab === modelData.name ? Theme.accentText : Theme.textPrimary

                            elide: Text.ElideRight
                        }

                        MouseArea {
                            id: tabMouse

                            anchors.fill: parent
                            hoverEnabled: true

                            enabled: root.isTabEnabled(modelData)

                            onClicked: tabController.currentTab = modelData.name
                        }
                    }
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
        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: Theme.closeBarHeight

            color: Theme.cardBackground
            border.color: Theme.separator
            border.width: 1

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

    // When any setting changes (including the Tail Drive checkbox), re-validate the current tab:
    // unchecking "Use tail drive" while on that tab should jump back to Account.
    Connections {
        target: settingsAdapter

        function onChanged() {
            root.ensureValidTab();
        }
    }

    Component.onCompleted: Qt.callLater(root.ensureValidTab)
}
