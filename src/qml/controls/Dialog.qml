import QtQuick
import QtQuick.Templates as T
import "qrc:/qml"
import "qrc:/qml/controls" // resolves the unqualified delegate: Button below to our themed compact button

/// A compact dialog: themed, 12px padding instead of the Basic style's larger
/// chrome. Used by the custom control server URL dialog.
T.Dialog {
    id: control

    implicitWidth: Math.max(implicitBackgroundWidth + leftInset + rightInset,
                            contentWidth + leftPadding + rightPadding,
                            implicitHeaderWidth,
                            implicitFooterWidth)
    implicitHeight: Math.max(implicitBackgroundHeight + topInset + bottomInset,
                             contentHeight + topPadding + bottomPadding
                             + (implicitHeaderHeight > 0 ? implicitHeaderHeight + spacing : 0)
                             + (implicitFooterHeight > 0 ? implicitFooterHeight + spacing : 0))

    padding: 12
    spacing: Theme.spacingUnit

    background: Rectangle {
        radius: Theme.cardRadius

        color: Theme.cardBackground
        border.color: Theme.cardBorder
        border.width: 1
    }

    header: Label {
        text: control.title
        visible: control.title
        elide: Label.ElideRight

        font.bold: true
        font.pixelSize: 14

        padding: 12

        color: Theme.textPrimary
    }

    footer: DialogButtonBox {
        padding: 12

        alignment: Qt.AlignRight

        delegate: Button { }
    }
}
