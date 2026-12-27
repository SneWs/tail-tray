import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

/// The about tab. Replaces tabAbout: the app icon, version strings and links come from
/// QmlAppAdapter (MainWindow formats the tailscale version), with the same trademark, copyright
/// and maintainer text as the widget UI.
Item {
    id: root

    ScrollView {
        anchors.fill: parent
        clip: true

        ScrollBar.vertical.policy: ScrollBar.AsNeeded

        ColumnLayout {
            width: root.width - Theme.spacingDouble
            x: Theme.pagePadding

            spacing: Theme.spacingUnit

            // ------------------------------------------------------------------ Icon + versions
            RowLayout {
                Layout.fillWidth: true
                spacing: Theme.spacingDouble

                Item { Layout.fillWidth: true }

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

                Item { Layout.fillWidth: true }
            }

            // ------------------------------------------------------------------ Trademark + copyright
            Label {
                Layout.fillWidth: true
                Layout.topMargin: Theme.spacingUnit

                wrapMode: Text.WordWrap

                text: qsTr("WireGuard is a registered trademark of Jason A. Donenfeld")

                color: Theme.textSecondary
            }

            Label {
                Layout.fillWidth: true

                wrapMode: Text.WordWrap

                text: qsTr("© 2024 Tailscale Inc. All rights reserved. " +
                           "Tailscale is a registered trademark of Tailscale Inc.")

                color: Theme.textSecondary
            }

            // ------------------------------------------------------------------ Not affiliated notice
            Label {
                Layout.fillWidth: true
                Layout.topMargin: Theme.spacingUnit

                wrapMode: Text.WordWrap

                textFormat: Text.RichText
                onLinkActivated: (link) => Qt.openUrlExternally(link)

                text: qsTr("<b>This software is not affiliated with Tailscale in any way, shape or form</b>. " +
                           "It's developed as an open source alternative with the intention of better " +
                           "integrating Tailscale with the Plasma desktop.")

                color: Theme.textSecondary
            }

            // ------------------------------------------------------------------ Maintainer + repo link
            Label {
                Layout.fillWidth: true
                Layout.topMargin: Theme.spacingUnit

                wrapMode: Text.WordWrap
                textFormat: Text.RichText
                onLinkActivated: (link) => Qt.openUrlExternally(link)

                text: qsTr("Written and maintained by " +
                           "<a href=\"mailto:marcus@grenangen.se\" style=\"color: %1; text-decoration: underline;\">marcus@grenangen.se</a>. " +
                           "Please visit the repo over at <a href=\"https://github.com/SneWs/tail-tray\" style=\"color: %1; text-decoration: underline;\">https://github.com/SneWs/tail-tray</a> " +
                           "for more information")
                    .arg(Theme.link.toString())

                color: Theme.textSecondary
            }

            Item { Layout.fillHeight: true }
        }
    }
}
