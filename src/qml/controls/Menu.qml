import QtQuick
import QtQuick.Templates as T
import QtQuick.Controls
import "qrc:/qml"
import "qrc:/qml/controls"

/// A compact menu: themed background and border, tight padding. The device and
/// add-account popups use this; the Basic style's 40px-tall menu rows and grey
/// border are replaced.
T.Menu {
    id: control

    implicitWidth: Math.max(implicitBackgroundWidth + leftInset + rightInset,
                            contentWidth + leftPadding + rightPadding)
    implicitHeight: Math.max(implicitBackgroundHeight + topInset + bottomInset,
                             contentHeight + topPadding + bottomPadding)

    margins: 4
    overlap: 1

    // Qualified so the delegate is this module's compact MenuItem, not the Basic
    // style's: an unqualified name here would resolve through QtQuick.Controls'
    // own scope and render palette-coloured (dark-on-dark) rows in dark mode.
    delegate: MenuItem { }

    contentItem: ListView {
        implicitHeight: contentHeight

        model: control.contentModel
        interactive: Window.window ? contentHeight + control.topPadding + control.bottomPadding > Window.window.height : false

        clip: true
        currentIndex: control.currentIndex

        ScrollIndicator.vertical: ScrollIndicator { }
    }

    background: Rectangle {
        implicitWidth: 200
        implicitHeight: 40

        radius: Theme.controlRadius

        color: Theme.cardBackground
        border.color: Theme.cardBorder
        border.width: 1
    }

    T.Overlay.modal: Rectangle {
        color: Qt.alpha("black", 0.3)
    }
}
