// LoPHarp · CipherSort
import QtQuick

// One of a few options, all of them in sight
Rectangle {
    id: root
    property var options: []
    property int current: 0
    property color accent: Theme.cyan
    signal picked(int index)

    implicitHeight: 36
    implicitWidth: 300
    color: Theme.bg
    border.color: Theme.border

    readonly property real cell: options.length ? (width - 2) / options.length : 0

    Rectangle {
        x: 1 + root.current * root.cell
        y: 1
        width: root.cell
        height: root.height - 2
        color: Theme.alpha(root.accent, 0.2)
        border.color: root.accent
        Behavior on x { enabled: app.animations; NumberAnimation { duration: 160; easing.type: Easing.OutCubic } }
    }
    Repeater {
        model: root.options
        Item {
            id: option
            required property int index
            required property string modelData
            x: 1 + index * root.cell
            width: root.cell
            height: root.height
            activeFocusOnTab: true
            Accessible.role: Accessible.RadioButton
            Accessible.name: modelData
            Accessible.checked: index === root.current
            Keys.onSpacePressed: root.picked(index)
            NeonText {
                anchors.fill: parent
                anchors.margins: 4
                text: option.modelData
                font.pixelSize: 13
                font.weight: option.index === root.current ? Font.DemiBold : Font.Normal
                fontSizeMode: Text.HorizontalFit
                minimumPixelSize: 10
                color: option.index === root.current || hover.hovered || option.activeFocus ? Theme.text : Theme.muted
                horizontalAlignment: Text.AlignHCenter
                verticalAlignment: Text.AlignVCenter
                elide: Text.ElideRight
            }
            HoverHandler { id: hover; cursorShape: Qt.PointingHandCursor }
            TapHandler { onTapped: root.picked(option.index) }
        }
    }
}
