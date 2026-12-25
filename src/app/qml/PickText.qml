// LoPHarp · CipherSort
import QtQuick
import QtQuick.Controls.Basic

// A word in the status bar that opens a short list upwards
AbstractButton {
    id: control
    property var options: []
    property string hint
    signal picked(string value)

    implicitHeight: 24
    implicitWidth: word.implicitWidth + 14
    hoverEnabled: true
    onClicked: popup.open()
    HoverHandler { cursorShape: Qt.PointingHandCursor }
    background: Rectangle { color: control.hovered ? Theme.raised : "transparent"; border.width: control.visualFocus ? 1 : 0; border.color: Theme.cyan }
    contentItem: NeonText {
        id: word
        text: control.text
        font.pixelSize: 12
        color: control.hovered ? Theme.text : Theme.muted
        horizontalAlignment: Text.AlignHCenter
        verticalAlignment: Text.AlignVCenter
    }
    Tip { visible: control.hovered && !popup.opened; text: control.hint }
    Popup {
        scale: Theme.zoom
        transformOrigin: Popup.TopLeft
        id: popup
        y: -height - 4
        x: control.width - width
        width: 170
        padding: 1
        background: Rectangle { color: Theme.panel; border.color: Theme.cyan }
        contentItem: Column {
            Repeater {
                model: control.options
                Rectangle {
                    id: item
                    required property string modelData
                    width: 168
                    height: 34
                    color: over.hovered ? Theme.alpha(Theme.cyan, 0.16) : Theme.panel
                    NeonText { x: 12; anchors.verticalCenter: parent.verticalCenter; text: item.modelData; color: item.modelData === control.text ? Theme.cyan : Theme.text; font.pixelSize: 13 }
                    HoverHandler { id: over; cursorShape: Qt.PointingHandCursor }
                    TapHandler {
                        onTapped: {
                            popup.close();
                            control.picked(item.modelData);
                        }
                    }
                }
            }
        }
    }
}
