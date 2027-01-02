import QtQuick
import QtQuick.Templates as T
import "qrc:/qml"

/// A compact text field: 28px tall, themed. Replaces the Basic style's 40px field
/// with its image-free border and palette colours.
T.TextField {
    id: control

    // The Templates' TextField has no implicit size of its own; the Basic style sets it
    // from the background/contentItem. Without this a field in a RowLayout collapses.
    implicitWidth: Math.max(implicitBackgroundWidth + leftInset + rightInset,
                            120) // a usable minimum so empty fields stay clickable
    implicitHeight: Theme.controlHeight

    leftPadding: 10
    rightPadding: 10

    font.pixelSize: 13

    color: Theme.controlText
    selectionColor: Theme.selectionBackground
    selectedTextColor: Theme.controlText
    placeholderTextColor: Theme.textMuted

    verticalAlignment: TextInput.AlignVCenter

    background: Rectangle {
        implicitHeight: Theme.controlHeight

        radius: Theme.controlRadius

        color: Theme.cardBackground
        border.color: control.activeFocus ? Theme.accent : Theme.controlBorder
        border.width: 1
    }
}
