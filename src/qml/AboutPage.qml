import QtQuick
import QtQuick.Controls.Basic
import "qrc:/qml/controls"
import QtQuick.Layouts

/// The about tab. Replaces tabAbout: the app icon, version strings and links come from
/// QmlAppAdapter (MainWindow formats the tailscale version), with the same trademark, copyright
/// and maintainer text as the widget UI.
ScrollView {
    id: root

    clip: true

    ScrollBar.vertical.policy: ScrollBar.AsNeeded

    ColumnLayout {
        x: Theme.pagePadding
        y: Theme.pagePadding

        width: root.availableWidth - Theme.pagePadding * 2

        spacing: Theme.spacingUnit

        // ------------------------------------------------------------------ Icon + versions
        Card {
            Layout.fillWidth: true

            RowLayout {
                anchors.centerIn: parent

                width: parent.width - Theme.spacingDouble * 2
                height: parent.height - Theme.spacingDouble

                spacing: Theme.spacingDouble

                Rectangle {
                    width: 92
                    height: 92

                    radius: Theme.controlRadius

                    color: "transparent"

                    Image {
                        anchors.fill: parent

                        fillMode: Image.PreserveAspectFit
                        smooth: true

                        sourceSize.width: 92
                        sourceSize.height: 92

                        source: "qrc:/tray/dark-on"
                    }
                }

                ColumnLayout {
                    spacing: Theme.spacingHalf

                    Label {
                        text: qsTr("Tailscale for Plasma Desktop")
                        font.bold: true

                        color: Theme.textPrimary
                    }

                    Label {
                        text: appAdapter.tailTrayVersion

                        color: Theme.textSecondary
                    }

                    Label {
                        text: appAdapter.tailscaleVersion

                        color: Theme.textSecondary
                    }
                }

                Item {
                    Layout.fillWidth: true
                }
            }
        }

        // ------------------------------------------------------------------ Trademark + copyright
        Card {
            id: trademarkCard

            Layout.fillWidth: true

            // The content layout is anchored with margins, and a layout's implicit size does
            // not know about its own anchors.margins — without this the card comes out a
            // margin pair too short and clips its last line.
            readonly property int cardMargin: Theme.spacingDouble

            implicitHeight: trademarkCardContent.implicitHeight + cardMargin * 2 + border.width * 2

            ColumnLayout {
                id: trademarkCardContent

                anchors.fill: parent
                anchors.margins: Theme.spacingDouble

                spacing: Theme.spacingHalf

                Label {
                    Layout.fillWidth: true

                    wrapMode: Text.WordWrap

                    text: qsTr("WireGuard is a registered trademark of Jason A. Donenfeld")

                    color: Theme.textSecondary
                }

                Label {
                    Layout.fillWidth: true

                    wrapMode: Text.WordWrap

                    text: qsTr("© 2024 Tailscale Inc. All rights reserved. " + "Tailscale is a registered trademark of Tailscale Inc.")

                    color: Theme.textSecondary
                }
            }
        }

        // ------------------------------------------------------------------ Not affiliated notice
        Card {
            id: affiliationCard

            Layout.fillWidth: true

            // See trademarkCard above for why the implicit height is compensated.
            readonly property int cardMargin: Theme.spacingDouble

            implicitHeight: affiliationCardContent.implicitHeight + cardMargin * 2 + border.width * 2

            ColumnLayout {
                id: affiliationCardContent

                anchors.fill: parent
                anchors.margins: Theme.spacingDouble

                spacing: Theme.spacingUnit

                Label {
                    Layout.fillWidth: true

                    wrapMode: Text.WordWrap

                    textFormat: Text.RichText
                    onLinkActivated: link => Qt.openUrlExternally(link)

                    text: qsTr("<b>This software is not affiliated with Tailscale in any way, shape or form</b>. " + "It's developed as an open source alternative with the intention of better " + "integrating Tailscale with the Plasma desktop.")

                    color: Theme.textSecondary
                }

                Label {
                    Layout.fillWidth: true

                    wrapMode: Text.WordWrap

                    textFormat: Text.RichText
                    onLinkActivated: link => Qt.openUrlExternally(link)

                    text: qsTr("Written and maintained by " + "<a href=\"mailto:marcus@grenangen.se\" style=\"color: %1; text-decoration: underline;\">marcus@grenangen.se</a>. " + "Please visit the repo over at <a href=\"https://github.com/SneWs/tail-tray\" style=\"color: %1; text-decoration: underline;\">https://github.com/SneWs/tail-tray</a> " + "for more information").arg(Theme.link)

                    color: Theme.textSecondary
                }
            }
        }

        Item {
            Layout.fillHeight: true
            Layout.minimumHeight: Theme.spacingUnit
        }
    }
}