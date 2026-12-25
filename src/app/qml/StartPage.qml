// LoPHarp · CipherSort
import QtQuick
import QtQuick.Layouts

// Nothing open yet: what to do first, and what was open last time
Item {
    id: root
    signal openWanted()

    ColumnLayout {
        anchors.centerIn: parent
        width: Math.min(620, parent.width - 60)
        spacing: 26

        Threads {
            Layout.fillWidth: true
            Layout.preferredHeight: 170
        }
        ColumnLayout {
            Layout.fillWidth: true
            spacing: 8
            NeonText {
                Layout.fillWidth: true
                horizontalAlignment: Text.AlignHCenter
                text: Tr.t("startTitle")
                font.pixelSize: 27
                font.weight: Font.DemiBold
                wrapMode: Text.WordWrap
            }
            Hint {
                Layout.fillWidth: true
                horizontalAlignment: Text.AlignHCenter
                font.pixelSize: 14
                text: Tr.t("startText")
            }
        }
        RowLayout {
            Layout.alignment: Qt.AlignHCenter
            spacing: 12
            NeonButton { implicitHeight: 46; filled: true; accent: Theme.green; glyph: "folderOpen"; text: Tr.t("openFile"); font.pixelSize: 16; onClicked: root.openWanted() }
            NeonButton { implicitHeight: 46; glyph: "newFile"; text: Tr.t("newList"); font.pixelSize: 16; onClicked: app.newDocument() }
        }
        ColumnLayout {
            visible: app.recent.length > 0
            Layout.fillWidth: true
            spacing: 2
            NeonText { text: Tr.t("recent"); color: Theme.muted; font.pixelSize: 13; font.weight: Font.DemiBold }
            Repeater {
                model: app.recent.slice(0, 5)
                Item {
                    id: item
                    required property string modelData
                    readonly property int cut: modelData.lastIndexOf("/")
                    Layout.fillWidth: true
                    implicitHeight: 36
                    Rectangle { anchors.fill: parent; color: Theme.raised; visible: over.hovered }
                    Icon {
                        id: icon
                        x: 8
                        anchors.verticalCenter: parent.verticalCenter
                        name: item.modelData.endsWith(".csort") ? "lock" : "file"
                        color: item.modelData.endsWith(".csort") ? Theme.purple : Theme.green
                    }
                    NeonText {
                        id: name
                        anchors.left: icon.right
                        anchors.leftMargin: 10
                        anchors.verticalCenter: parent.verticalCenter
                        text: item.modelData.substring(item.cut + 1)
                    }
                    Hint {
                        anchors.left: name.right
                        anchors.leftMargin: 14
                        anchors.right: parent.right
                        anchors.rightMargin: 8
                        anchors.verticalCenter: parent.verticalCenter
                        wrapMode: Text.NoWrap
                        elide: Text.ElideMiddle
                        horizontalAlignment: Text.AlignRight
                        text: item.modelData.substring(0, item.cut)
                    }
                    HoverHandler { id: over; cursorShape: Qt.PointingHandCursor }
                    TapHandler { onTapped: app.open(item.modelData) }
                }
            }
        }
    }
}
