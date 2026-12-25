// LoPHarp · CipherSort
import QtQuick
import QtQuick.Controls.Basic

Slider {
    id: control
    property color accent: Theme.cyan

    implicitHeight: 28
    implicitWidth: 200
    snapMode: Slider.SnapAlways
    HoverHandler { cursorShape: Qt.PointingHandCursor }

    background: Rectangle {
        x: control.leftPadding
        y: control.topPadding + control.availableHeight / 2 - 2
        width: control.availableWidth
        height: 4
        color: Theme.border
        Rectangle {
            width: control.visualPosition * parent.width
            height: parent.height
            color: control.accent
        }
    }
    handle: Rectangle {
        x: control.leftPadding + control.visualPosition * (control.availableWidth - width)
        y: control.topPadding + control.availableHeight / 2 - height / 2
        implicitWidth: 10
        implicitHeight: 20
        color: control.pressed || control.visualFocus ? Theme.text : control.accent
    }
}
