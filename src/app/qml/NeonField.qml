// LoPHarp · CipherSort
import QtQuick
import QtQuick.Controls.Basic

TextField {
    id: control
    property color accent: Theme.cyan
    property bool wrong: false

    implicitHeight: 40
    leftPadding: 12
    rightPadding: 12
    color: Theme.text
    placeholderTextColor: Theme.faint
    selectionColor: Theme.alpha(Theme.cyan, 0.35)
    selectedTextColor: Theme.text
    selectByMouse: true
    font.family: Theme.ui
    font.pixelSize: Theme.normal
    verticalAlignment: TextInput.AlignVCenter
    Accessible.name: placeholderText

    background: Item {
        Glow {
            color: control.wrong ? Theme.danger : control.accent
            strength: control.wrong ? 0.8 : control.activeFocus ? 0.7 : 0
            Behavior on strength { enabled: app.animations; NumberAnimation { duration: 140 } }
        }
        Rectangle {
            anchors.fill: parent
            color: Theme.bg
            border.color: control.wrong ? Theme.danger : control.activeFocus ? control.accent : control.hovered ? Theme.faint : Theme.border
        }
    }
}
