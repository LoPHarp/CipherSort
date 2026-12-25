// LoPHarp · CipherSort
import QtQuick

// Neon light around a rectangle. Four thin frames instead of a blur, so it
// costs nothing on a weak video card.
Item {
    id: root
    property color color: Theme.cyan
    property real strength: 1

    anchors.fill: parent
    visible: strength > 0.01
    Repeater {
        model: 4
        Rectangle {
            required property int index
            anchors.fill: parent
            anchors.margins: -1 - index
            color: "transparent"
            border.color: root.color
            opacity: root.strength * [0.34, 0.18, 0.09, 0.04][index]
        }
    }
}
