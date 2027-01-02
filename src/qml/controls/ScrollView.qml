import QtQuick
import QtQuick.Templates as T

/// A compact scroll view: keeps the Basic style's behaviour but wires the themed
/// ScrollBar in, so pages that set ScrollBar.vertical.policy get the app colours.
///
/// Only vertical scrolling: every page's content is a width-bound layout that fits the
/// viewport, so a horizontal scrollbar would only ever appear from rounding or a stray
/// wide child — and the pages read better without one. The horizontal bar stays
/// AlwaysOff, which also keeps the Flickable from consuming horizontal wheel/drag.
T.ScrollView {
    id: control

    implicitWidth: Math.max(implicitBackgroundWidth + leftInset + rightInset,
                            contentWidth + leftPadding + rightPadding)
    implicitHeight: Math.max(implicitBackgroundHeight + topInset + bottomInset,
                             contentHeight + topPadding + bottomPadding)

    ScrollBar.vertical: ScrollBar {
        parent: control
        x: control.mirrored ? 0 : control.width - width
        y: control.topPadding
        height: control.availableHeight

        active: control.ScrollBar.horizontal.active
    }

    ScrollBar.horizontal: ScrollBar {
        parent: control
        x: control.leftPadding
        y: control.height - height
        width: control.availableWidth

        policy: T.ScrollBar.AlwaysOff

        active: control.ScrollBar.vertical.active
    }
}
