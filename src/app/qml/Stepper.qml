// LoPHarp · CipherSort
import QtQuick

Row {
    id: root
    property int value: 1
    property int from: 1
    property int to: 99
    signal moved(int value)

    IconButton {
        glyph: "down"
        enabled: root.value > root.from
        onClicked: root.moved(root.value - 1)
    }
    NeonText {
        width: 30
        height: 36
        text: root.value
        horizontalAlignment: Text.AlignHCenter
        verticalAlignment: Text.AlignVCenter
        font.weight: Font.DemiBold
    }
    IconButton {
        glyph: "up"
        enabled: root.value < root.to
        onClicked: root.moved(root.value + 1)
    }
}
