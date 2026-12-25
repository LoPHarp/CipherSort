// LoPHarp · CipherSort
import QtQuick
import QtQuick.Controls.Basic

AbstractButton {
    id: control
    property color accent: Theme.cyan
    property bool filled: false
    property string glyph
    property string hint

    readonly property color ink: !enabled ? Theme.faint : filled ? Theme.bg : accent

    implicitHeight: 40
    implicitWidth: content.implicitWidth + 32
    hoverEnabled: true
    font.family: Theme.ui
    font.pixelSize: Theme.normal
    font.weight: Font.DemiBold
    Accessible.name: text

    HoverHandler { cursorShape: control.enabled ? Qt.PointingHandCursor : Qt.ArrowCursor }

    background: Item {
        Glow {
            color: control.accent
            strength: !control.enabled ? 0 : control.visualFocus ? 1.6 : control.hovered ? 1 : control.filled ? 0.45 : 0
            Behavior on strength { enabled: app.animations; NumberAnimation { duration: 140 } }
        }
        Rectangle {
            anchors.fill: parent
            color: !control.enabled ? Theme.panel
                 : control.filled ? (control.down ? Qt.darker(control.accent, 1.25) : control.accent)
                 : Theme.alpha(control.accent, control.down ? 0.28 : control.hovered ? 0.15 : 0.06)
            border.color: !control.enabled ? Theme.border : control.visualFocus ? Theme.text : Theme.alpha(control.accent, control.hovered || control.filled ? 1 : 0.6)
        }
    }
    contentItem: Item {
        implicitWidth: content.implicitWidth
        Row {
            id: content
            anchors.centerIn: parent
            spacing: 8
            Icon {
                visible: control.glyph !== ""
                name: control.glyph
                color: control.ink
                anchors.verticalCenter: parent.verticalCenter
            }
            NeonText {
                visible: control.text !== ""
                width: Math.min(implicitWidth, control.width - 24 - (control.glyph !== "" ? 26 : 0))
                text: control.text
                font: control.font
                color: control.ink
                elide: Text.ElideRight
                anchors.verticalCenter: parent.verticalCenter
            }
        }
    }
    Tip { visible: control.hovered && control.hint !== ""; text: control.hint }
}
