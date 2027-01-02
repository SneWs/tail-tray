import QtQuick
import QtQuick.Window
import QtQuick.Controls.Basic
import "qrc:/qml"
import "qrc:/qml/controls"

/// A hover tooltip that follows the mouse, positioned below-right of it with a
/// small offset — the way Qt Widgets placed tooltips. The attached ToolTip
/// (Basic style) centres its popup over the item and puts it above, covering the
/// very element that triggered it; this keeps the tip clear of both the cursor
/// and the hovered content.
///
/// Usage: wrap the row that explains itself, e.g.
///
///     HoverTip { text: qsTr("...") ; CheckBoxRow { ... } }
///
/// The tip is clamped to the window so it never spills off-screen; when there is
/// no room below, it flips above the cursor instead.
Item {
    id: root

    property string text

    /// Offset from the cursor to the tip's top-left corner, in logical pixels.
    property int offset: 16

    /// Delay before the tip appears, in milliseconds.
    property int delay: 500

    default property alias content: contentItem.data

    implicitWidth: contentItem.childrenRect.width
    implicitHeight: contentItem.childrenRect.height

    Item {
        id: contentItem

        anchors.fill: parent
    }

    MouseArea {
        id: hoverArea

        anchors.fill: parent

        hoverEnabled: true
        propagateComposedEvents: true

        onEntered: showTimer.restart()
        onExited: {
            showTimer.stop();
            tip.close();
        }

        onPositionChanged: (mouse) => {
            if (tip.visible)
                tip.positionTip(mouse.x, mouse.y);
        }

        // Let the row underneath receive the press/click — this area only tracks hover.
        onPressed: (mouse) => mouse.accepted = false;
        onClicked: (mouse) => mouse.accepted = false;
        onPressAndHold: (mouse) => mouse.accepted = false;
        onWheel: (wheel) => wheel.accepted = false;
    }

    Timer {
        id: showTimer

        interval: root.delay
        repeat: false

        onTriggered: {
            tip.text = root.text;
            tip.open();
            tip.positionTip(hoverArea.mouseX, hoverArea.mouseY);
        }
    }

    /// Measures the tip text at its natural, unwrapped width. QQuickControl
    /// resizes a control's contentItem to the popup's available width, which
    /// would feed back into the wrapping metrics and deadlock the sizing; this
    /// standalone Text is never resized, so its implicitWidth stays the true
    /// single-line width.
    Text {
        id: measurer

        visible: false

        text: root.text
        font: tip.font
    }

    ToolTip {
        id: tip

        parent: root

        // The tip must not steal the hover from the row underneath it.
        modal: false

        closePolicy: Popup.NoAutoClose

        // Long explanations wrap at a readable width instead of stretching the
        // tip across the whole card.
        readonly property int maxWidth: 320

        // Size to the content, clamped so long text wraps at maxWidth instead
        // of spanning the card. QQuickControl then gives the content item the
        // popup's available width, and the wrapped text grows the height.
        width: Math.min(measurer.implicitWidth + leftPadding + rightPadding,
                        maxWidth + leftPadding + rightPadding)

        contentItem: Text {
            text: tip.text
            font: tip.font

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

        function positionTip(mx, my) {
            // Place the tip below-right of the cursor.
            var x = mx + root.offset;
            var y = my + root.offset;

            // Keep it inside the window: clamp horizontally, and flip above the
            // cursor when there is no room below.
            var windowWidth = root.Window.window ? root.Window.window.width : width;

            if (x + width > windowWidth)
                x = windowWidth - width - 4;

            if (y + height > root.Window.window.height)
                y = my - height - root.offset;

            tip.x = Math.max(4, x);
            tip.y = Math.max(4, y);
        }
    }
}
