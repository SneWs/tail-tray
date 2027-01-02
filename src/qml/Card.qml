import QtQuick

/// A rounded card shell every page's content sits on: background, border and radius in one place
/// so the pages stop repeating them. Callers drop their layout straight into the default property;
/// it is anchored just inside the border so children never overlap it.
///
/// The implicit size follows the content: a Rectangle has none of its own, so layouts (RowLayout,
/// ColumnLayout inside ScrollViews) would otherwise size a card to zero and it would never paint.
/// The content item's own implicit size (which layouts compute from their children) feeds the
/// card's implicit size, so a content-sized card is exactly as big as its layout. Cards managed
/// by Layout.fillWidth / fillHeight ignore the implicit size anyway.
Rectangle {
    id: card

    default property alias content: contentItem.data

    radius: Theme.cardRadius
    color: Theme.cardBackground
    border.color: Theme.cardBorder
    border.width: 1

    implicitWidth: contentItem.implicitWidth + border.width * 2
    implicitHeight: contentItem.implicitHeight + border.width * 2

    Item {
        id: contentItem

        anchors.fill: parent
        anchors.margins: card.border.width

        // A plain Item has no implicit size, so forward the layout child's. The first visible
        // child with a non-zero implicit size wins; that is the layout the caller dropped in.
        readonly property Item contentLayout: {
            for (var i = 0; i < children.length; ++i) {
                var child = children[i];

                if (child.implicitWidth > 0 || child.implicitHeight > 0)
                    return child;
            }

            return null;
        }

        implicitWidth: contentLayout ? contentLayout.implicitWidth : 0
        implicitHeight: contentLayout ? contentLayout.implicitHeight : 0
    }
}
