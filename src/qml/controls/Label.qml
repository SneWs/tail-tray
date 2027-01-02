import QtQuick
import QtQuick.Templates as T

/// A compact Label: the pages use plain Labels everywhere, and this keeps the
/// default font size consistent (13px) so the compact controls line up with them.
T.Label {
    id: control

    font.pixelSize: 13
}
