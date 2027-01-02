import QtQuick
import QtQuick.Templates as T
import "qrc:/qml"

/// A compact scroll indicator: thin, themed. The ScrollView pages use this so the
/// scrollbar matches the app colours instead of the Basic style's grey.
T.ScrollBar {
    id: control

    implicitWidth: Math.max(implicitBackgroundWidth + leftInset + rightInset,
                            implicitContentWidth + leftPadding + rightPadding)
    implicitHeight: Math.max(implicitBackgroundHeight + topInset + bottomInset,
                             implicitContentHeight + topPadding + bottomPadding)

    padding: 2
    visible: control.policy !== T.ScrollBar.AlwaysOff
    minimumSize: orientation === Qt.Horizontal ? height / width : width / height

    contentItem: Rectangle {
        implicitWidth: control.interactive ? 6 : 3
        implicitHeight: control.interactive ? 6 : 3

        radius: width / 2

        color: control.pressed ? Theme.textSecondary : Theme.textMuted

        opacity: 0.0

        states: State {
            name: "active"
            when: control.policy === T.ScrollBar.AlwaysOn || (control.active && control.size < 1.0)
            PropertyChanges { control.contentItem.opacity: 0.75 }
        }

        transitions: Transition {
            from: "active"
            reversible: true
            ParallelAnimation {
                NumberAnimation { properties: "opacity"; duration: 150; easing.type: Easing.InOutQuad }
            }
        }
    }
}
