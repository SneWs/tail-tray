import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

/// The account list plus the active account's details. Replaces tabAccount + AccountsTabUiManager:
/// selection, bolding of the active entry and the profile picture all come from QmlAccountAdapter.
Item {
    id: root

    // The list needs room for its own content, as lstAccounts did.
    readonly property int minimumListWidth: 220

    RowLayout {
        anchors.fill: parent
        spacing: Theme.spacingDouble

        // ------------------------------------------------------------------ Account list + Add button
        ColumnLayout {
            Layout.alignment: Qt.AlignTop | Qt.AlignLeft
            Layout.minimumWidth: root.minimumListWidth
            spacing: Theme.spacingUnit

            Rectangle {
                Layout.fillHeight: true
                Layout.preferredWidth: root.minimumListWidth

                radius: Theme.cardRadius
                color: Theme.cardBackground
                border.color: Theme.cardBorder
                border.width: 1

                ListView {
                    id: accountsList

                    anchors.fill: parent
                    anchors.margins: 1 // Inside the border
                    clip: true

                    model: accountAdapter.accounts

                    delegate: Rectangle {
                        required property int index
                        required property string tailnet
                        required property string loginName
                        required property bool isActive

                        width: accountsList.width
                        height: Math.max(implicitHeight, Theme.spacingUnit * 6)

                        radius: Theme.controlRadius
                        color: accountsList.currentIndex === index ? Theme.selectionBackground
                                                                   : (mouseArea.containsMouse ? Theme.controlHover : "transparent")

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
                                const m = accountAdapter.accounts;

                                accountAdapter.selectedAccountId =
                                    m.data(m.index(index, 0), Qt::UserRole + 1);
                            }
                        }
                    }

                    // Clear the selection when the model is rebuilt, as onAccountsListed did.
                    Connections {
                        target: accountAdapter

                        function onAccountsChanged() {
                            accountsList.currentIndex = -1;
                            accountAdapter.selectedAccountId = "";
                        }
                    }

                    // Nothing selected yet: show the placeholder like the widget's empty list.
                    Label {
                        anchors.centerIn: parent

                        visible: accountsList.count === 0 || accountsList.currentIndex < 0
                        text: qsTr("No account selected")

                        color: Theme.textMuted
                    }
                }
            }

            RowLayout {
                Layout.fillWidth: true
                spacing: Theme.spacingUnit

                Button {
                    id: addAccountButton

                    Layout.minimumWidth: 100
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

                    Dialog {
                        id: customUrlDialog

                        modal: true
                        anchors.centerIn: Overlay.overlay
                        title: qsTr("Custom Control Server URL")

                        standardButtons: Dialog.Ok | Dialog.Cancel

                        ColumnLayout {
                            anchors.fill: parent
                            spacing: Theme.spacingUnit

                            TextField {
                                Layout.fillWidth: true

                                id: customUrlField
                                text: "https://"
                                placeholderText: qsTr("URL:")

                                selectAllOnFocus: true
                            }
                        }

                        onAccepted: accountAdapter.loginWithCustomUrl(customUrlField.text.trim())
                    }
                }

                Item { Layout.fillWidth: true }
            }
        }

        // ------------------------------------------------------------------ Account details card
        Rectangle {
            Layout.fillWidth: true
            Layout.alignment: Qt.AlignTop

            radius: Theme.cardRadius
            color: Theme.cardBackground
            border.color: Theme.cardBorder
            border.width: 1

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

                        // A null pixmap means "no picture yet"; show the fallback instead.
                        source: accountAdapter.profilePic.isNull ? "qrc:/tray/dark-on"
                                                                 : accountAdapter.profilePic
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
                RowLayout {
                    Layout.topMargin: Theme.spacingUnit

                    Label {
                        Layout.minimumWidth: 90
                        text: qsTr("Tailnet")

                        font.bold: true
                        color: Theme.textPrimary
                    }

                    Label {
                        Layout.fillWidth: true

                        text: accountAdapter.loginName
                        elide: Text.ElideRight

                        color: Theme.textSecondary
                    }
                }

                RowLayout {
                    Label {
                        Layout.minimumWidth: 90
                        text: qsTr("Email")

                        font.bold: true
                        color: Theme.textPrimary
                    }

                    Label {
                        Layout.fillWidth: true

                        text: accountAdapter.email
                        elide: Text.ElideRight

                        color: Theme.textSecondary
                    }
                }

                RowLayout {
                    Label {
                        Layout.minimumWidth: 90
                        text: qsTr("Status")

                        font.bold: true
                        color: Theme.textPrimary
                    }

                    Label {
                        Layout.fillWidth: true

                        text: accountAdapter.backendState
                        elide: Text.ElideRight

                        color: Theme.textSecondary
                    }
                }

                // Logout / Admin console for the active account; Activate Account otherwise.
                RowLayout {
                    Layout.topMargin: Theme.spacingUnit

                    Item { Layout.fillWidth: true }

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

                    Item { Layout.fillWidth: true }
                }

                RowLayout {
                    visible: accountAdapter.selectedAccountIsActive && accountAdapter.keyExpiry.length > 0

                    Label {
                        Layout.minimumWidth: 90
                        text: qsTr("Key expires")

                        font.bold: true
                        color: Theme.textPrimary
                    }

                    Label {
                        Layout.fillWidth: true

                        text: accountAdapter.keyExpiry
                        elide: Text.ElideRight

                        color: Theme.textSecondary
                    }
                }

                Button {
                    Layout.alignment: Qt.AlignHCenter
                    Layout.topMargin: Theme.spacingUnit

                    visible: accountAdapter.selectedAccountIsActive
                    text: qsTr("Reauthenticate...")

                    onClicked: accountAdapter.addAccount()
                }

                Item { Layout.fillHeight: true }
            }
        }
    }
}
