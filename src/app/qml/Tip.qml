import QtQuick
import QtQuick.Controls.Basic

ToolTip {
    id: tip
    delay: 450
    padding: 8
    leftPadding: 10
    rightPadding: 10
    contentItem: NeonText {
        text: tip.text
        font.pixelSize: Theme.small
    }
    background: Rectangle {
        color: Theme.raised
        border.color: Theme.border
    }
}
