import QtQuick
import QtQuick.Templates as T
import "qrc:/qml"

/// A compact ToolTip: themed background, small padding. Used by the settings
/// checkbox rows that explain themselves on hover.
T.ToolTip {
    id: control

    implicitWidth: Math.max(implicitBackgroundWidth + leftInset + rightInset,
                            contentWidth + leftPadding + rightPadding)
    implicitHeight: Math.max(implicitBackgroundHeight + topInset + bottomInset,
                             contentHeight + topPadding + bottomPadding)

    padding: 6

    delay: 500

    contentItem: Text {
        text: control.text
        font: control.font

        color: Theme.controlText

        wrapMode: Text.WordWrap
    }

    background: Rectangle {
        implicitWidth: 200
        implicitHeight: 40

        radius: Theme.controlRadius

        color: Theme.cardBackground
        border.color: Theme.cardBorder
        border.width: 1
    }
}
