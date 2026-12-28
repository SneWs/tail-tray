import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

/// The `tailscale netcheck` report. Replaces tabNetworkStatus: a read-only two column table with
/// alternating row colours, filled from QmlNetworkStatusAdapter's report model. The header rows and
/// the sorted latencies already come out of the adapter, so this page only renders them.
Item {
    id: root

    ScrollView {
        anchors.fill: parent
        clip: true

        ScrollBar.vertical.policy: ScrollBar.AsNeeded

        ColumnLayout {
            width: root.width - Theme.spacingDouble
            x: Theme.pagePadding

            spacing: 0

            Rectangle {
                Layout.fillWidth: true

                radius: Theme.cardRadius
                color: Theme.cardBackground
                border.color: Theme.cardBorder
                border.width: 1

                ColumnLayout {
                    anchors.fill: parent
                    anchors.margins: 1 // Inside the border

                    spacing: 0

                    // The table header, as twNetworkStatus had.
                    Rectangle {
                        Layout.fillWidth: true
                        height: Theme.spacingUnit * 4

                        radius: Theme.controlRadius

                        color: "transparent"

                        RowLayout {
                            anchors.fill: parent
                            anchors.leftMargin: Theme.spacingUnit
                            anchors.rightMargin: Theme.spacingUnit

                            spacing: Theme.spacingUnit

                            Label {
                                Layout.preferredWidth: 200

                                text: qsTr("Property")
                                font.bold: true

                                color: Theme.textPrimary
                            }

                            Label {
                                Layout.fillWidth: true

                                text: qsTr("Value")
                                font.bold: true

                                color: Theme.textPrimary
                            }
                        }
                    }

                    Rectangle {
                        Layout.fillWidth: true
                        height: 1
                        color: Theme.separator
                    }

                    ListView {
                        id: reportList

                        Layout.fillWidth: true
                        Layout.fillHeight: true

                        clip: true

                        model: networkStatusAdapter.report

                        // The report is read-only, so no selection; the rows only show values.
                        delegate: Rectangle {
                            required property int index
                            required property string propertyRole
                            required property string valueRole
                            required property bool isHeader

                            width: reportList.width
                            height: Math.max(implicitHeight, Theme.spacingUnit * 4)

                            // Alternating rows, as the table had (except on Windows where it was
                            // off; keeping them everywhere since this is the same page).
                            color: index % 2 === 0 ? "transparent" : Theme.rowAlternating

                            RowLayout {
                                anchors.fill: parent
                                anchors.leftMargin: Theme.spacingUnit
                                anchors.rightMargin: Theme.spacingUnit

                                spacing: Theme.spacingUnit

                                Label {
                                    Layout.preferredWidth: 200

                                    text: propertyRole

                                    // Header rows stand out, as the widget's did.
                                    font.bold: isHeader

                                    elide: Text.ElideRight

                                    color: Theme.textPrimary
                                }

                                Label {
                                    Layout.fillWidth: true

                                    text: valueRole
                                    elide: Text.ElideRight

                                    color: Theme.textSecondary
                                }
                            }
                        }
                    }

                    // Empty state before the first netcheck.
                    Label {
                        anchors.centerIn: parent

                        visible: reportList.count === 0
                        text: qsTr("Waiting for network status...")

                        color: Theme.textMuted
                    }
                }
            }

            Item {
                Layout.fillHeight: true
            }
        }
    }
}
