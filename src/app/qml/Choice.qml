// LoPHarp · CipherSort
import QtQuick
import QtQuick.Controls.Basic

// Drop-down list. `index` comes from outside, picked() asks to change it.
AbstractButton {
    id: control
    property var options: []
    property int index: 0
    property color accent: Theme.cyan
    signal picked(int index)

    implicitHeight: 40
    implicitWidth: 200
    hoverEnabled: true
    Accessible.role: Accessible.ComboBox
    Accessible.name: options[index] ?? ""
    onClicked: popup.opened ? popup.close() : popup.open()
    Keys.onDownPressed: if (index + 1 < options.length) picked(index + 1)
    Keys.onUpPressed: if (index > 0) picked(index - 1)
    HoverHandler { cursorShape: Qt.PointingHandCursor }

    background: Rectangle {
        color: Theme.bg
        border.color: control.visualFocus || popup.opened ? control.accent : control.hovered ? Theme.faint : Theme.border
    }
    contentItem: Item {
        NeonText {
            anchors.fill: parent
            anchors.leftMargin: 12
            anchors.rightMargin: 34
            text: control.options[control.index] ?? ""
            elide: Text.ElideRight
            verticalAlignment: Text.AlignVCenter
        }
        Icon {
            anchors.right: parent.right
            anchors.rightMargin: 10
            anchors.verticalCenter: parent.verticalCenter
            name: popup.opened ? "up" : "down"
            size: 16
            color: Theme.muted
        }
    }
    Popup {
        id: popup
        y: control.height + 2
        width: control.width
        height: Math.min(list.contentHeight + 2, 340)
        padding: 1
        scale: Theme.zoom
        transformOrigin: Popup.TopLeft
        margins: 8
        closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutsideParent
        background: Rectangle {
            color: Theme.panel
            border.color: control.accent
        }
        contentItem: ListView {
            id: list
            clip: true
            model: control.options
            boundsBehavior: Flickable.StopAtBounds
            ScrollBar.vertical: ThinBar {}
            delegate: Rectangle {
                id: item
                required property int index
                required property string modelData
                width: ListView.view.width
                height: 36
                color: hover.hovered ? Theme.alpha(control.accent, 0.16) : "transparent"
                NeonText {
                    anchors.fill: parent
                    anchors.leftMargin: 12
                    anchors.rightMargin: 30
                    text: item.modelData
                    color: item.index === control.index ? control.accent : Theme.text
                    elide: Text.ElideRight
                    verticalAlignment: Text.AlignVCenter
                }
                Icon {
                    visible: item.index === control.index
                    anchors.right: parent.right
                    anchors.rightMargin: 10
                    anchors.verticalCenter: parent.verticalCenter
                    name: "check"
                    size: 15
                    color: control.accent
                }
                HoverHandler { id: hover; cursorShape: Qt.PointingHandCursor }
                TapHandler {
                    onTapped: {
                        control.picked(item.index);
                        popup.close();
                    }
                }
            }
        }
    }
}
