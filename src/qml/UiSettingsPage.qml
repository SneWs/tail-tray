import QtQuick
import QtQuick.Controls.Basic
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
            Layout.fillWidth: true

            RowLayout {
                anchors.fill: parent
                anchors.margins: Theme.spacingUnit + Theme.spacingHalf

                spacing: Theme.spacingDouble

                ColumnLayout {
                    Layout.minimumWidth: 140
                    Layout.maximumWidth: 140

                    spacing: Theme.spacingHalf

                    Label {
                        text: qsTr("Theme Override")
                        font.bold: true

                        color: Theme.textPrimary
                    }

                    Label {
                        text: qsTr("Icon theme override (force dark or light icon theme)")

                        wrapMode: Text.WordWrap

                        color: Theme.textSecondary
                    }
                }

                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: Theme.spacingHalf

                    ComboBox {
                        id: themeCombo

                        Layout.fillWidth: true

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