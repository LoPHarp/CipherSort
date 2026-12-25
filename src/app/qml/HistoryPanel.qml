// LoPHarp · CipherSort
import QtQuick
import QtQuick.Layouts

ToolPanel {
    id: root
    readonly property bool usable: app.doc !== null && app.doc.state !== Document.Locked

    title: Tr.t("history")
    about: usable ? Tr.t("historyAbout") : Tr.t("historyNone")

    Column {
        id: rail
        Layout.fillWidth: true
        visible: root.usable
        Repeater {
            model: root.usable ? app.doc.steps : []
            Item {
                id: step
                required property int index
                required property var modelData
                readonly property bool now: index === app.doc.position
                readonly property bool future: index > app.doc.position
                width: rail.width
                height: 46
                Rectangle { anchors.fill: parent; anchors.leftMargin: 26; color: Theme.raised; visible: over.hovered || step.now }
                Rectangle {
                    x: 10
                    width: 2
                    y: step.index === 0 ? parent.height / 2 : 0
                    height: step.index === 0 || step.index === app.doc.steps.length - 1 ? parent.height / 2 : parent.height
                    color: step.future ? Theme.border : Theme.cyan
                }
                Rectangle {
                    x: 11 - width / 2
                    anchors.verticalCenter: parent.verticalCenter
                    width: step.now ? 14 : 8
                    height: width
                    rotation: 45
                    color: step.now ? Theme.cyan : step.future ? Theme.border : Theme.bg
                    border.color: step.future ? Theme.border : Theme.cyan
                }
                Column {
                    anchors.left: parent.left
                    anchors.leftMargin: 38
                    anchors.verticalCenter: parent.verticalCenter
                    spacing: 2
                    NeonText {
                        text: Tr.t("step_" + step.modelData.kind)
                        font.weight: step.now ? Font.DemiBold : Font.Normal
                        color: step.future ? Theme.faint : Theme.text
                    }
                    Hint { text: step.modelData.kind === "typed" ? Tr.t("lineNumber", step.modelData.count) : Tr.t("lines", step.modelData.count) }
                }
                Hint {
                    anchors.right: parent.right
                    anchors.rightMargin: 10
                    anchors.verticalCenter: parent.verticalCenter
                    text: step.modelData.time
                }
                HoverHandler { id: over; cursorShape: Qt.PointingHandCursor }
                TapHandler { onTapped: app.doc.goTo(step.index) }
            }
        }
    }
}
