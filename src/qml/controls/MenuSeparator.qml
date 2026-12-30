import QtQuick
import QtQuick.Templates as T
import "qrc:/qml"

/// A compact menu separator, matching the MenuItem row height.
T.MenuSeparator {
    id: control

    implicitHeight: 1
    padding: 4

    contentItem: Rectangle {
        implicitWidth: 200
        implicitHeight: 1

        color: Theme.separator
    }
}
