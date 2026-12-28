import QtQuick

/// A rounded card shell every page's content sits on: background, border and radius in one place
/// so the pages stop repeating them. Callers drop their layout straight into the default property;
/// it is anchored just inside the border so children never overlap it.
Rectangle {
    id: card

    default property alias content: contentItem.data

    radius: Theme.cardRadius
    color: Theme.cardBackground
    border.color: Theme.cardBorder
    border.width: 1

    Item {
        id: contentItem

        anchors.fill: parent
        anchors.margins: card.border.width
    }
}