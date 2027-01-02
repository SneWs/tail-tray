import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Basic
import "qrc:/qml/controls"
import QtQuick.Layouts

/// The account list plus the active account's details. Replaces tabAccount + AccountsTabUiManager:
/// selection, bolding of the active entry and the profile picture all come from QmlAccountAdapter.
Item {
    id: root

    // The list needs room for its own content, as lstAccounts did.
    readonly property int minimumListWidth: 240

    /// Selects the active account so its details show without a click; falls back to the first
    /// row when none is marked active. Runs on model changes and once at startup, because the
    /// backend can answer before this page exists (then no change signal ever arrives).
    function selectAccount() {
        accountsList.currentIndex = -1;
        accountAdapter.selectedAccountId = "";

        const count = accountsList.count;

        // The delegate already received working role values (the rows render tailnet/loginName),
        // so read them back through the list's own accessor instead of calling data() by hand:
        // QAbstractItemModel::data returns {} for unknown roles and QVariant{} stringifies to
        // undefined in this Qt build. currentIndex plus the delegate's exposed properties are the
        // reliable path.
        for (var i = 0; i < count; ++i) {
            accountsList.currentIndex = i;

            const item = accountsList.currentItem;
            const isActive = item ? item.isActive : false;

            if (isActive) {
                accountAdapter.selectedAccountId = String(item.id);

                return;
            }
        }

        if (count > 0) {
            accountsList.currentIndex = 0;

            const item = accountsList.currentItem;

            accountAdapter.selectedAccountId = item ? String(item.id) : "";
        }
    }

    RowLayout {
        id: row

        anchors.fill: parent
        anchors.margins: Theme.pagePadding

        spacing: Theme.spacingDouble

        // ------------------------------------------------------------------ Account list + Add button
        ColumnLayout {
            // Fixed-width column: preferred AND maximum, so a stretched RowLayout (which happened
            // when the details card was hidden) cannot widen it, and aligned top-left like the
            // widget UI's column was.
            Layout.preferredWidth: root.minimumListWidth
            Layout.maximumWidth: root.minimumListWidth
            Layout.alignment: Qt.AlignTop | Qt.AlignLeft
            Layout.fillHeight: true
            spacing: Theme.spacingUnit

            Card {
                Layout.fillWidth: true
                Layout.fillHeight: true

                ListView {
                    id: accountsList

                    anchors.fill: parent
                    clip: true

                    model: accountAdapter.accounts

                    delegate: Rectangle {
                        required property int index
                        required property string id
                        required property string tailnet
                        required property string loginName
                        required property bool isActive

                        width: accountsList.width
                        height: Math.max(implicitHeight, Theme.spacingUnit * 6)

                        radius: Theme.controlRadius
                        color: accountsList.currentIndex === index ? Theme.selectionBackground : (mouseArea.containsMouse ? Theme.rowHover : "transparent")

                        ColumnLayout {
                            anchors.left: parent.left
                            anchors.right: parent.right
                            anchors.verticalCenter: parent.verticalCenter
                            anchors.margins: Theme.spacingUnit

                            spacing: 0

                            Label {
                                Layout.fillWidth: true

                                text: tailnet
                                font.bold: isActive && accountAdapter.multipleAccounts
                                elide: Text.ElideRight

                                color: Theme.textPrimary
                            }

                            Label {
                                Layout.fillWidth: true

                                text: loginName
                                font.bold: isActive && accountAdapter.multipleAccounts
                                elide: Text.ElideRight

                                color: Theme.textSecondary
                            }
                        }

                        MouseArea {
                            id: mouseArea

                            anchors.fill: parent
                            hoverEnabled: true

                            onClicked: {
                                accountsList.currentIndex = index;

                                // The id role is what the adapter keys its selection on.
                                accountAdapter.selectedAccountId = id;
                            }
                        }
                    }

                    // Clear the selection when the model is rebuilt, as onAccountsListed did.
                    Connections {
                        target: accountAdapter

                        function onAccountsChanged() {
                            root.selectAccount();
                        }
                    }

                    // The model can already be populated when this page is created (the backend
                    // answers before the window opens), so onAccountsChanged never fires. Pick the
                    // same account up front in that case.
                    Component.onCompleted: Qt.callLater(root.selectAccount)

                    // Only an empty list gets the placeholder; a populated one always has a
                    // selection thanks to the auto-select above.
                    Label {
                        anchors.centerIn: parent

                        visible: accountsList.count === 0
                        text: qsTr("No account selected")

                        color: Theme.textMuted
                    }
                }
            }

            Button {
                id: addAccountButton

                Layout.fillWidth: true
                text: qsTr("Add account")

                // The old button had a QMenu with Add account and Custom Control Server URL.
                onClicked: addAccountMenu.popup(addAccountButton)

                Menu {
                    id: addAccountMenu

                    MenuItem {
                        text: qsTr("Add account")

                        onTriggered: accountAdapter.addAccount()
                    }

                    MenuItem {
                        text: qsTr("Custom Control Server URL")

                        onTriggered: customUrlDialog.open()
                    }
                }

                // The dialog is anchored to the window overlay so it centres on the whole page,
                // not on the little button column. It mirrors the widget-era
                // CustomControlServerDlg: a control server URL plus an optional admin console URL.
                Dialog {
                    id: customUrlDialog

                    modal: true
                    parent: Overlay.overlay

                    anchors.centerIn: parent

                    title: qsTr("Custom Control Server")

                    standardButtons: Dialog.Ok | Dialog.Cancel

                    // Pre-fill from the saved values whenever the dialog opens, so re-opening it
                    // shows what is currently configured. The control server itself is not
                    // persisted, so it always starts fresh like the widget dialog did.
                    onAboutToShow: {
                        controlServerField.text = "https://";
                        adminConsoleField.text = accountAdapter.adminConsoleUrl;

                        controlServerField.forceActiveFocus();
                    }

                    ColumnLayout {
                        anchors.fill: parent
                        spacing: Theme.spacingUnit

                        Label {
                            text: qsTr("Control Server URL:")
                            color: Theme.controlText

                            font.bold: true
                        }

                        TextField {
                            id: controlServerField
                            Layout.fillWidth: true
                            placeholderText: qsTr("https://headscale.example.com")

                            onActiveFocusChanged: if (activeFocus)
                                selectAll()
                        }

                        Item { Layout.minimumHeight: Theme.spacingUnit }

                        Label {
                            text: qsTr("Admin Console URL:")
                            color: Theme.controlText

                            font.bold: true
                        }

                        TextField {
                            id: adminConsoleField
                            Layout.fillWidth: true
                            placeholderText: qsTr("https://headscale.example.com/admin")

                            ToolTip.text: qsTr("Leave empty to automatically use {control server URL}/admin")
                            ToolTip.visible: hovered
                        }
                    }

                    onAccepted: accountAdapter.loginWithCustomUrl(controlServerField.text.trim(),
                                                                 adminConsoleField.text.trim())
                }
            }
        }

        // ------------------------------------------------------------------ Account details card
        Card {
            Layout.fillWidth: true
            Layout.fillHeight: true

            // The details only exist while an account is selected, as lblUsername & co. did.
            visible: accountAdapter.hasAccountDetails

            ColumnLayout {
                anchors.fill: parent
                anchors.margins: Theme.spacingDouble
                spacing: Theme.spacingUnit

                // Profile picture. The adapter scales it to 92x92 already; an empty pixmap falls
                // back to the app icon so there is always something in the frame.
                Rectangle {
                    Layout.alignment: Qt.AlignHCenter

                    width: 92
                    height: 92
                    radius: Theme.controlRadius

                    color: Theme.controlBackground
                    border.color: Theme.controlBorder
                    border.width: 1

                    clip: true

                    Image {
                        anchors.fill: parent

                        fillMode: Image.PreserveAspectFit
                        smooth: true

                        sourceSize.width: 92
                        sourceSize.height: 92

                        // No URL means "no picture yet"; show the fallback instead. Image loads
                        // the URL itself, so the adapter's cached pixmap is not needed here.
                        source: accountAdapter.profilePicUrl.length > 0 ? accountAdapter.profilePicUrl : "qrc:/tray/dark-on"
                    }
                }

                Label {
                    Layout.alignment: Qt.AlignHCenter
                    Layout.topMargin: Theme.spacingHalf

                    text: accountAdapter.displayName
                    font.bold: true

                    color: Theme.textPrimary
                }

                // Tailnet / Email / Status rows with bold titles, as the widget had.
                DetailRow {
                    label: qsTr("Tailnet")
                    value: accountAdapter.loginName
                }

                DetailRow {
                    label: qsTr("Email")
                    value: accountAdapter.email
                }

                DetailRow {
                    label: qsTr("Status")
                    value: accountAdapter.backendState
                }

                DetailRow {
                    visible: accountAdapter.selectedAccountIsActive && accountAdapter.keyExpiry.length > 0

                    label: qsTr("Key expires")
                    value: accountAdapter.keyExpiry
                }

                // Logout / Admin console for the active account; Activate Account otherwise.
                RowLayout {
                    Layout.topMargin: Theme.spacingUnit

                    Item {
                        Layout.fillWidth: true
                    }

                    Button {
                        visible: accountAdapter.selectedAccountIsActive
                        text: qsTr("Logout")

                        onClicked: accountAdapter.logout()
                    }

                    Button {
                        visible: accountAdapter.selectedAccountIsActive
                        text: qsTr("Admin Console")

                        onClicked: accountAdapter.openAdminConsole()
                    }

                    Button {
                        visible: !accountAdapter.selectedAccountIsActive && accountAdapter.hasAccountDetails
                        text: qsTr("Activate Account")

                        onClicked: accountAdapter.switchToAccount(accountAdapter.selectedAccountId)
                    }

                    Item {
                        Layout.fillWidth: true
                    }
                }

                Button {
                    Layout.alignment: Qt.AlignHCenter
                    Layout.topMargin: Theme.spacingUnit

                    visible: accountAdapter.selectedAccountIsActive
                    text: qsTr("Reauthenticate...")

                    onClicked: accountAdapter.addAccount()
                }

                Item {
                    Layout.fillHeight: true
                }
            }
        }
    }

    /// One label/value detail row, as the widget's bold-title + value rows were laid out.
    component DetailRow: RowLayout {
        property string label
        property string value

        Layout.fillWidth: true

        Label {
            Layout.minimumWidth: 90

            text: label
            font.bold: true

            color: Theme.textPrimary
        }

        Label {
            Layout.fillWidth: true

            text: value
            elide: Text.ElideRight

            color: Theme.textSecondary
        }
    }
}