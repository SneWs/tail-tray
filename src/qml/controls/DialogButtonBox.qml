import QtQuick
import QtQuick.Templates as T
import "qrc:/qml"
import "qrc:/qml/controls" // resolves the unqualified delegate: Button below to our themed compact button

/// A compact dialog button box: the OK/Cancel buttons of the custom URL dialog
/// use the themed Button, so this only sets the layout metrics.
T.DialogButtonBox {
    id: control

    implicitWidth: Math.max(implicitBackgroundWidth + leftInset + rightInset,
                            (control.count === 1 ? implicitContentWidth * 2 : implicitContentWidth) + leftPadding + rightPadding)
    implicitHeight: Math.max(implicitBackgroundHeight + topInset + bottomInset,
                             implicitContentHeight + topPadding + bottomPadding)

    contentWidth: contentItem.contentWidth

    spacing: Theme.spacingHalf
    padding: 0
    alignment: count === 1 ? Qt.AlignRight : undefined

    delegate: Button {
        width: control.count === 1 ? control.availableWidth / 2 : undefined
    }

    contentItem: ListView {
        implicitWidth: contentWidth

        model: control.contentModel
        spacing: control.spacing

        orientation: ListView.Horizontal
        boundsBehavior: Flickable.StopAtBounds
        snapMode: ListView.SnapToItem
    }

    background: Rectangle {
        implicitHeight: 40

        x: 1; y: 1
        width: parent.width - 2
        height: parent.height - 2

        color: "transparent"
    }
}
