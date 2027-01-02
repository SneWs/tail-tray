import QtQuick
import QtQuick.Templates as T
import "qrc:/qml"

/// A compact, themed button. The Basic style's 40px-tall buttons with palette
/// greys are too big and ignore the app theme; this one is 28px tall, uses the
/// Theme colours and keeps the same press/hover feedback.
T.Button {
    id: control

    // The Templates' Button has no implicit size of its own — the Basic style sets it from
    // the background/contentItem. Without this the button lays out at zero width.
    implicitWidth: Math.max(implicitBackgroundWidth + leftInset + rightInset,
                            implicitContentWidth + leftPadding + rightPadding)
    implicitHeight: Math.max(Theme.controlHeight,
                            implicitBackgroundHeight + topInset + bottomInset,
                            implicitContentHeight + topPadding + bottomPadding)

    padding: 4
    horizontalPadding: 12

    font.pixelSize: 13

    contentItem: Text {
        leftPadding: control.horizontalPadding
        rightPadding: control.horizontalPadding

        text: control.text
        font: control.font

        color: control.down ? Theme.controlPressed
             : (control.hovered ? Theme.accentText : Theme.controlText)

        horizontalAlignment: Text.AlignHCenter
        verticalAlignment: Text.AlignVCenter

        elide: Text.ElideRight
    }

    background: Rectangle {
        implicitWidth: 80
        implicitHeight: Theme.controlHeight

        radius: Theme.controlRadius

        color: control.down ? Theme.controlPressed
             : (control.hovered ? Theme.controlHover : Theme.controlBackground)

        border.color: control.enabled ? Theme.controlBorder : Qt.alpha(Theme.controlBorder, 0.5)
        border.width: 1

        opacity: control.enabled ? 1.0 : 0.55
    }
}
