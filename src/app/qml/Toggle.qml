// LoPHarp · CipherSort
import QtQuick
import QtQuick.Controls.Basic

AbstractButton {
    id: control
    property color accent: Theme.cyan
    property string note
    signal flipped(bool on)

    // `on` comes from outside, the click only asks to change it
    property bool on: false
    checkable: false
    onClicked: flipped(!on)

    implicitHeight: Math.max(34, content.implicitHeight + 10)
    implicitWidth: 200
    hoverEnabled: true
    Accessible.role: Accessible.CheckBox
    Accessible.name: text
    Accessible.checked: on
    HoverHandler { cursorShape: Qt.PointingHandCursor }

    contentItem: Item {
        Column {
            id: content
            anchors.left: parent.left
            anchors.right: knobTrack.left
            anchors.rightMargin: 12
            anchors.verticalCenter: parent.verticalCenter
            spacing: 2
            NeonText {
                width: parent.width
                text: control.text
                color: !control.enabled ? Theme.faint : control.hovered || control.on ? Theme.text : Theme.muted
                wrapMode: Text.WordWrap
            }
            Hint {
                visible: control.note !== ""
                width: parent.width
                text: control.note
            }
        }
        Rectangle {
            id: knobTrack
            anchors.right: parent.right
            anchors.verticalCenter: parent.verticalCenter
            width: 38
            height: 18
            color: control.on ? Theme.alpha(control.accent, 0.22) : Theme.bg
            border.color: control.visualFocus ? Theme.text : control.on && control.enabled ? control.accent : Theme.border
            Rectangle {
                x: control.on ? parent.width - width - 3 : 3
                anchors.verticalCenter: parent.verticalCenter
                width: 14
                height: 12
                color: control.on && control.enabled ? control.accent : Theme.faint
                Behavior on x { enabled: app.animations; NumberAnimation { duration: 120; easing.type: Easing.OutCubic } }
            }
        }
    }
    background: null
}
