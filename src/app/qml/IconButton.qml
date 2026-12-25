// LoPHarp · CipherSort
import QtQuick
import QtQuick.Controls.Basic

AbstractButton {
    id: control
    property string glyph
    property color accent: Theme.cyan
    property int size: 18
    property string hint: text

    implicitWidth: 36
    implicitHeight: 36
    hoverEnabled: true
    focusPolicy: Qt.TabFocus
    Accessible.name: hint

    HoverHandler { cursorShape: control.enabled ? Qt.PointingHandCursor : Qt.ArrowCursor }

    background: Rectangle {
        color: control.checked ? Theme.alpha(control.accent, 0.18) : control.hovered && control.enabled ? Theme.raised : "transparent"
        border.width: control.visualFocus || control.checked ? 1 : 0
        border.color: control.accent
    }
    contentItem: Icon {
        name: control.glyph
        size: control.size
        color: !control.enabled ? Theme.faint : control.checked || control.hovered ? control.accent : Theme.muted
    }
    Tip { visible: control.hovered && text !== ""; text: control.hint }
}
