import QtQuick
import QtQuick.Templates as T
import QtQuick.Controls
import "qrc:/qml"

/// A compact combo box: 28px tall, themed, with a drawn arrow. The Basic style's
/// 50px combo and its image-based indicator are replaced by this.
T.ComboBox {
    id: control

    // The Templates' ComboBox has no implicit size of its own; without this it lays
    // out at zero width inside layouts (the Basic style sets it from the pieces).
    implicitWidth: Math.max(implicitBackgroundWidth + leftInset + rightInset,
                            contentItem.implicitWidth + leftPadding + rightPadding)
    implicitHeight: Theme.controlHeight

    leftPadding: 10
    rightPadding: 26

    font.pixelSize: 13

    delegate: ItemDelegate {
        width: control.width

        text: control.textRole ? (Array.isArray(control.model) ? modelData[control.textRole] : model[control.textRole]) : modelData

        highlighted: control.highlightedIndex === index

        contentItem: Text {
            text: control.textRole ? (Array.isArray(control.model) ? modelData[control.textRole] : model[control.textRole]) : modelData

            font: control.font
            color: highlighted ? Theme.accentText : Theme.controlText

            verticalAlignment: Text.AlignVCenter

            elide: Text.ElideRight
        }

        background: Rectangle {
            implicitHeight: Theme.menuRowHeight

            color: highlighted ? Theme.accent : "transparent"
        }
    }

    popup: Popup {
        y: control.height + 2
        width: control.width

        implicitHeight: contentItem.implicitHeight + 2

        padding: 1

        contentItem: ListView {
            clip: true

            implicitHeight: contentHeight

            model: control.popup.visible ? control.delegateModel : null
            currentIndex: control.highlightedIndex

            ScrollIndicator.vertical: ScrollIndicator { }
        }

        background: Rectangle {
            radius: Theme.controlRadius

            color: Theme.cardBackground
            border.color: Theme.cardBorder
            border.width: 1
        }
    }

    contentItem: Text {
        leftPadding: control.leftPadding
        rightPadding: control.rightPadding

        text: control.displayText

        font: control.font
        color: Theme.controlText

        verticalAlignment: Text.AlignVCenter

        elide: Text.ElideRight
    }

    background: Rectangle {
        implicitHeight: Theme.controlHeight

        radius: Theme.controlRadius

        color: control.hovered ? Theme.controlHover : Theme.controlBackground
        border.color: control.visualFocus ? Theme.accent : Theme.controlBorder
        border.width: 1
    }

    indicator: Canvas {
        x: control.width - width - 8
        y: control.topPadding + (control.availableHeight - height) / 2

        width: 10
        height: 8

        contextType: "2d"

        onPaletteChanged: requestPaint()
        onWidthChanged: requestPaint()
        onHeightChanged: requestPaint()

        onPaint: {
            var ctx = getContext("2d");

            ctx.reset();
            ctx.strokeStyle = Theme.textSecondary;
            ctx.lineWidth = 1.5;
            ctx.lineCap = "round";
            ctx.lineJoin = "round";

            // A single down chevron, as a combo box indicator usually is.
            ctx.beginPath();
            ctx.moveTo(1, 2);
            ctx.lineTo(5, 6);
            ctx.lineTo(9, 2);
            ctx.stroke();
        }
    }
}
