// LoPHarp · CipherSort
import QtQuick
import QtQuick.Controls.Basic

AbstractButton {
    id: control
    property color accent: Theme.cyan

    implicitHeight: 32
    implicitWidth: label.implicitWidth + 24
    hoverEnabled: true
    HoverHandler { cursorShape: Qt.PointingHandCursor }
    background: Rectangle {
        color: Theme.alpha(control.accent, control.down ? 0.3 : control.hovered ? 0.16 : 0.05)
        border.color: control.visualFocus || control.hovered ? control.accent : Theme.border
    }
    contentItem: NeonText {
        id: label
        text: control.text
        font.pixelSize: 13
        color: !control.enabled ? Theme.faint : control.hovered ? Theme.text : Theme.muted
        horizontalAlignment: Text.AlignHCenter
        verticalAlignment: Text.AlignVCenter
    }
}
