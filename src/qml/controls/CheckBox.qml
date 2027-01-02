import QtQuick
import QtQuick.Templates as T
import "qrc:/qml"

/// A compact checkbox: 18px indicator instead of the Basic style's 28px, with
/// the theme colours and a drawn tick (no image assets needed).
T.CheckBox {
    id: control

    implicitHeight: Theme.controlHeight
    // Without text the control is just the indicator; size it so RowLayouts place
    // a following label exactly `spacing` away instead of overlapping the box.
    implicitWidth: control.text
                   ? Math.max(implicitBackgroundWidth + leftInset + rightInset,
                              implicitContentWidth + leftPadding + rightPadding)
                   : indicator.implicitWidth + leftPadding + rightPadding
    spacing: Theme.spacingHalf
    padding: Theme.spacingHalf

    indicator: Rectangle {
        implicitWidth: 18
        implicitHeight: 18

        x: control.text ? (control.mirrored ? control.width - width - control.rightPadding : control.leftPadding)
                        : control.leftPadding + (control.availableWidth - width) / 2
        y: control.topPadding + (control.availableHeight - height) / 2

        radius: 4

        color: control.checked ? Theme.accent : Theme.checkIndicator
        border.color: control.checked ? Theme.accent : Theme.checkIndicatorBorder
        border.width: 1

        // The tick, drawn as two lines so no PNG is needed.
        Canvas {
            anchors.fill: parent

            visible: control.checked

            onPaint: {
                var ctx = getContext("2d");

                ctx.reset();
                ctx.strokeStyle = Theme.accentText;
                ctx.lineWidth = 2;
                ctx.lineCap = "round";

                ctx.beginPath();
                ctx.moveTo(4, 9.5);
                ctx.lineTo(7.5, 13);
                ctx.lineTo(14, 5.5);
                ctx.stroke();
            }
        }
    }

    contentItem: Text {
        leftPadding: control.indicator && !control.mirrored && control.text ? control.indicator.width + control.spacing : 0
        rightPadding: control.indicator && control.mirrored && control.text ? control.indicator.width + control.spacing : 0

        text: control.text
        font: control.font

        color: Theme.controlText

        verticalAlignment: Text.AlignVCenter
    }
}
