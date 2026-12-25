// LoPHarp · CipherSort
import QtQuick
import QtQuick.Controls.Basic

// The tools, always in the same place. The names stay under the icons.
Rectangle {
    id: rail
    property string current
    signal picked(string name)

    readonly property var tools: [
        { name: "sort", glyph: "sort", key: "toolSort", accent: Theme.cyan },
        { name: "protect", glyph: "shield", key: "toolProtect", accent: Theme.purple },
        { name: "links", glyph: "link", key: "toolLinks", accent: Theme.blue },
        { name: "edit", glyph: "wand", key: "toolEdit", accent: Theme.green },
        { name: "batch", glyph: "files", key: "toolBatch", accent: Theme.purple },
        { name: "history", glyph: "history", key: "toolHistory", accent: Theme.cyan },
        { name: "settings", glyph: "gear", key: "toolSettings", accent: Theme.cyan }
    ]

    implicitWidth: 104
    color: Theme.panel
    Rectangle { width: 1; height: parent.height; color: Theme.border }

    component Tool: AbstractButton {
        id: tool
        required property var modelData
        required property int index
        readonly property bool current: rail.current === modelData.name
        width: rail.width
        height: 68
        hoverEnabled: true
        Accessible.name: Tr.t(modelData.key)
        HoverHandler { cursorShape: Qt.PointingHandCursor }
        onClicked: rail.picked(modelData.name)
        background: Rectangle {
            anchors.leftMargin: 1
            color: tool.current ? Theme.bg : tool.hovered ? Theme.raised : "transparent"
            Rectangle { visible: tool.current || tool.visualFocus; anchors.right: parent.right; width: 3; height: parent.height; color: tool.modelData.accent }
        }
        contentItem: Column {
            topPadding: 12
            spacing: 6
            Icon {
                width: parent.width
                name: tool.modelData.glyph
                size: 24
                color: tool.current ? tool.modelData.accent : tool.hovered ? Theme.text : Theme.muted
            }
            NeonText {
                width: parent.width
                text: Tr.t(tool.modelData.key)
                font.pixelSize: 12
                fontSizeMode: Text.HorizontalFit
                minimumPixelSize: 9
                horizontalAlignment: Text.AlignHCenter
                color: tool.current ? Theme.text : Theme.muted
            }
        }
    }
    Column {
        Repeater {
            model: rail.tools.slice(0, 6)
            Tool {}
        }
    }
    Column {
        anchors.bottom: parent.bottom
        Repeater {
            model: rail.tools.slice(6)
            Tool {}
        }
    }
}
