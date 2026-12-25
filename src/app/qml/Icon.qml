// LoPHarp · CipherSort
import QtQuick

Text {
    property string name
    property int size: 18

    text: Glyphs.map[name] ?? ""
    color: Theme.text
    font.family: Theme.icons
    font.pixelSize: size
    horizontalAlignment: Text.AlignHCenter
    verticalAlignment: Text.AlignVCenter
    renderType: Text.NativeRendering
    Accessible.ignored: true
}
