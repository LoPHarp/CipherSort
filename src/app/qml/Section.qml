// LoPHarp · CipherSort
import QtQuick
import QtQuick.Layouts

ColumnLayout {
    id: root
    property string title
    default property alias content: inner.data

    Layout.fillWidth: true
    spacing: 8
    NeonText {
        visible: root.title !== ""
        text: root.title
        font.pixelSize: 13
        font.weight: Font.DemiBold
        color: Theme.muted
    }
    ColumnLayout {
        id: inner
        Layout.fillWidth: true
        spacing: 8
    }
}
