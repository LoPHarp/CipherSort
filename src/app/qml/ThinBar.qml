// LoPHarp · CipherSort
import QtQuick
import QtQuick.Controls.Basic

ScrollBar {
    id: bar
    property color accent: Theme.faint

    implicitWidth: 12
    implicitHeight: 12
    minimumSize: 0.05
    padding: 3
    policy: size < 1 ? ScrollBar.AlwaysOn : ScrollBar.AlwaysOff
    contentItem: Rectangle {
        implicitWidth: 6
        implicitHeight: 6
        color: bar.pressed ? Theme.cyan : bar.hovered ? Theme.muted : bar.accent
    }
    background: Rectangle { color: Theme.alpha(Theme.panel, 0.6) }
}
