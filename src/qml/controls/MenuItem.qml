import QtQuick
import QtQuick.Templates as T
import "qrc:/qml"

/// A compact menu item: 26px rows, themed. Used by the Add-account and device
/// context menus; the Basic style's 40px rows are too tall for these popups.
T.MenuItem {
    id: control

    // The Templates' MenuItem has no implicit size of its own; the Basic style sets it
    // from the contentItem. Without this menu rows collapse in popups.
    implicitWidth: Math.max(implicitBackgroundWidth + leftInset + rightInset,
                            contentItem.implicitWidth + leftPadding + rightPadding)
    implicitHeight: Theme.menuRowHeight
    padding: 8

    font.pixelSize: 13

    contentItem: Text {
        leftPadding: control.padding + (control.checkable && control.indicator ? control.indicator.width + control.spacing : 0)
        rightPadding: control.padding + (control.subMenu && control.arrow ? control.arrow.width + control.spacing : 0)

        text: control.text
        font: control.font

        color: control.highlighted ? Theme.accentText : Theme.controlText

        verticalAlignment: Text.AlignVCenter

        elide: Text.ElideRight
    }

    indicator: Rectangle {
        implicitWidth: 14
        implicitHeight: 14

        x: control.mirrored ? control.width - width - control.padding : control.padding
        y: control.topPadding + (control.availableHeight - height) / 2

        radius: 3

        visible: control.checked
        color: Theme.accent

        Canvas {
            anchors.fill: parent

            onPaint: {
                var ctx = getContext("2d");

                ctx.reset();
                ctx.strokeStyle = Theme.accentText;
                ctx.lineWidth = 1.5;
                ctx.lineCap = "round";

                ctx.beginPath();
                ctx.moveTo(3, 7);
                ctx.lineTo(6, 10);
                ctx.lineTo(11, 4);
                ctx.stroke();
            }
        }
    }

    arrow: Canvas {
        x: control.mirrored ? control.padding : control.width - width - control.padding
        y: control.topPadding + (control.availableHeight - height) / 2

        width: 6
        height: 10

        visible: control.subMenu
        contextType: "2d"

        onPaint: {
            var ctx = getContext("2d");

            ctx.reset();
            ctx.strokeStyle = Theme.textSecondary;
            ctx.lineWidth = 1.5;
            ctx.lineCap = "round";

            ctx.beginPath();
            ctx.moveTo(1, 1);
            ctx.lineTo(5, 5);
            ctx.lineTo(1, 9);
            ctx.stroke();
        }
    }

    background: Rectangle {
        implicitHeight: Theme.menuRowHeight

        color: control.highlighted ? Theme.accent : "transparent"
    }
}
