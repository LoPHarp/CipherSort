// LoPHarp · CipherSort
import QtQuick
import QtQuick.Layouts

RowLayout {
    property alias name: left.text
    property alias value: right.text
    Layout.fillWidth: true
    Hint { id: left; Layout.preferredWidth: 110; font.pixelSize: 13; lineHeight: 1 }
    NeonText {
        id: right
        Layout.fillWidth: true
        font.pixelSize: 13
        horizontalAlignment: Text.AlignRight
        wrapMode: Text.WordWrap
    }
}
