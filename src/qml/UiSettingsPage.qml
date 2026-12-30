import QtQuick
import QtQuick.Controls.Basic
import "qrc:/qml/controls"
import QtQuick.Layouts

/// The UI settings. Replaces tabUISettings: the theme override combo writes straight into
/// QmlSettingsAdapter, whose `changed` signal makes MainWindow re-apply the override and refresh
/// the theme (the same path the old combo handler used).
Item {
    id: root

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: Theme.pagePadding

        spacing: Theme.spacingUnit

        Card {
            id: themeCard

            Layout.fillWidth: true

            // The content layout is anchored with margins, and a layout's implicit size does
            // not know about its own anchors.margins — without this the card comes out a
            // margin pair too short and clips the description.
            readonly property int cardMargin: Theme.spacingUnit + Theme.spacingHalf

            implicitHeight: themeCardContent.implicitHeight + cardMargin * 2 + border.width * 2

            ColumnLayout {
                id: themeCardContent

                anchors.fill: parent
                anchors.margins: Theme.spacingUnit + Theme.spacingHalf

                spacing: Theme.spacingHalf

                // Title and the control on one line, description full-width below — the
                // two-column variant sized the card from single-line implicit heights and
                // clipped the wrapped description.
                RowLayout {
                    Layout.fillWidth: true

                    spacing: Theme.spacingDouble

                    Label {
                        text: qsTr("Theme Override")
                        font.bold: true

                        color: Theme.textPrimary
                    }

                    ComboBox {
                        id: themeCombo

                        Layout.preferredWidth: 200

                        // Follow System = "", Dark = "dark", Light = "light", as the widget had it.
                        model: ListModel {
                            ListElement {
                                name: qsTr("Follow System")
                                value: ""
                            }
                            ListElement {
                                name: qsTr("Dark")
                                value: "dark"
                            }
                            ListElement {
                                name: qsTr("Light")
                                value: "light"
                            }
                        }

                        textRole: "name"

                        // The current value is the adapter's preferedTheme.
                        currentIndex: {
                            const theme = settingsAdapter.preferedTheme;
                            if (theme === "dark")
                                return 1;
                            if (theme === "light")
                                return 2;
                            return 0; // Follow System, or anything unrecognised
                        }

                        onActivated: settingsAdapter.preferedTheme = model.get(index).value
                    }

                    Item {
                        Layout.fillWidth: true
                    }
                }

                Label {
                    Layout.fillWidth: true

                    text: qsTr("Icon theme override (force dark or light icon theme)")

                    wrapMode: Text.WordWrap

                    color: Theme.textSecondary
                }
            }
        }

        Item {
            Layout.fillWidth: true
        }

        Item {
            Layout.fillHeight: true
        }
    }
}