// LoPHarp · CipherSort
import QtQuick
import QtQuick.Layouts

ToolPanel {
    id: root
    readonly property SortTool tool: app.sorting
    readonly property bool usable: app.doc !== null && app.doc.state !== Document.Locked && !app.doc.busy

    title: Tr.t("sort")
    about: Tr.t("sortAbout")

    // -- the loom
    ColumnLayout {
        Layout.fillWidth: true
        spacing: 6

        Rectangle {
            id: frame
            Layout.fillWidth: true
            implicitHeight: 178
            color: Theme.bg
            border.color: Theme.border

            Loom {
                id: loom
                anchors.fill: parent
                anchors.margins: 1
                source: root.tool
                colors: Theme.groups
                highlight: groupList.hot
                onRewired: {
                    if (!app.animations) {
                        progress = 1;
                        return;
                    }
                    weave.restart();
                }
                NumberAnimation on progress {
                    id: weave
                    running: false
                    from: 0
                    to: 1
                    duration: 620
                    easing.type: Easing.InOutCubic
                }
                NumberAnimation on pulse {
                    id: light
                    running: false
                    from: 0
                    to: 1.15
                    duration: 900
                    easing.type: Easing.InOutQuad
                }
            }
            Hint {
                visible: root.tool.before === 0 || !root.usable
                anchors.centerIn: parent
                width: parent.width - 40
                horizontalAlignment: Text.AlignHCenter
                text: root.usable ? Tr.t("loomEmpty") : Tr.t("loomLocked")
            }
            Connections {
                target: root.tool
                function onApplied() { if (app.animations) light.restart(); }
            }
        }
        RowLayout {
            Layout.fillWidth: true
            visible: root.usable
            Hint { text: Tr.t("loomBefore", root.tool.before) }
            Item { Layout.fillWidth: true }
            Hint {
                visible: root.tool.duplicateCount > 0
                color: root.tool.duplicates === 1 ? Theme.danger : Theme.muted
                text: Tr.t("loomCopies", root.tool.duplicateCount)
            }
            Item { Layout.fillWidth: true; visible: root.tool.duplicateCount > 0 }
            Hint { text: Tr.t("loomAfter", root.tool.after); color: Theme.cyan }
        }
    }

    Section {
        title: Tr.t("presets")
        Flow {
            Layout.fillWidth: true
            spacing: 6
            Repeater {
                model: [["az", "presetAz"], ["clean", "presetClean"], ["sites", "presetSites"], ["letters", "presetLetters"], ["numbers", "presetNumbers"]]
                Chip {
                    required property var modelData
                    text: Tr.t(modelData[1])
                    onClicked: root.tool.preset(modelData[0])
                }
            }
        }
    }

    Section {
        title: Tr.t("groupBy")
        Choice {
            Layout.fillWidth: true
            options: [Tr.t("groupNone"), Tr.t("groupPrefix"), Tr.t("groupLetter"), Tr.t("groupSite"), Tr.t("groupColumn"), Tr.t("groupLength"), Tr.t("groupSame")]
            index: root.tool.groupBy
            onPicked: i => root.tool.groupBy = i
        }
        RowLayout {
            visible: root.tool.groupBy === 1
            Layout.fillWidth: true
            spacing: 12
            Hint { text: Tr.t("prefixLength", root.tool.prefixLength); Layout.preferredWidth: 130 }
            NeonSlider {
                Layout.fillWidth: true
                from: 1
                to: 30
                stepSize: 1
                value: root.tool.prefixLength
                onMoved: root.tool.prefixLength = value
            }
        }
        RowLayout {
            visible: root.tool.groupBy === 4
            Layout.fillWidth: true
            spacing: 8
            Hint { text: Tr.t("separator") }
            NeonField {
                Layout.preferredWidth: 64
                text: root.tool.separator
                font.family: Theme.mono
                horizontalAlignment: Text.AlignHCenter
                onTextEdited: root.tool.separator = text
            }
            Item { Layout.fillWidth: true }
            Hint { text: Tr.t("columnNumber") }
            Stepper {
                from: 1
                to: 99
                value: root.tool.column
                onMoved: v => root.tool.column = v
            }
        }
        Segments {
            visible: root.tool.groupBy !== 0
            Layout.fillWidth: true
            options: [Tr.t("groupsByName"), Tr.t("groupsBySize"), Tr.t("groupsAsMet")]
            current: root.tool.groupOrder
            onPicked: i => root.tool.groupOrder = i
        }
        Toggle {
            visible: root.tool.groupBy !== 0
            Layout.fillWidth: true
            text: Tr.t("groupHeaders")
            on: root.tool.headers
            onFlipped: v => root.tool.headers = v
        }
    }

    Section {
        title: root.tool.groupBy === 0 ? Tr.t("orderAll") : Tr.t("orderInside")
        RowLayout {
            Layout.fillWidth: true
            spacing: 8
            Choice {
                Layout.fillWidth: true
                options: [Tr.t("orderOriginal"), Tr.t("orderAlphabet"), Tr.t("orderNumber"), Tr.t("orderDate"), Tr.t("orderLength"), Tr.t("orderRandom")]
                index: root.tool.orderBy
                onPicked: i => root.tool.orderBy = i
            }
            IconButton {
                Layout.preferredWidth: 40
                Layout.preferredHeight: 40
                enabled: root.tool.orderBy !== 5
                glyph: root.tool.descending ? "arrowUp" : "arrowDown"
                checked: root.tool.descending
                hint: root.tool.descending ? Tr.t("descending") : Tr.t("ascending")
                onClicked: root.tool.descending = !root.tool.descending
            }
            IconButton {
                visible: root.tool.orderBy === 5
                Layout.preferredWidth: 40
                Layout.preferredHeight: 40
                glyph: "refresh"
                hint: Tr.t("shuffleAgain")
                onClicked: root.tool.orderBy = 5
            }
        }
    }

    Section {
        title: Tr.t("duplicates")
        Segments {
            Layout.fillWidth: true
            accent: root.tool.duplicates === 1 ? Theme.danger : Theme.cyan
            options: [Tr.t("dupKeep"), Tr.t("dupRemove"), Tr.t("dupMove")]
            current: root.tool.duplicates
            onPicked: i => root.tool.duplicates = i
        }
        Choice {
            Layout.fillWidth: true
            options: [Tr.t("sameExact"), Tr.t("sameCase"), Tr.t("sameLink")]
            index: root.tool.sameWhen
            onPicked: i => root.tool.sameWhen = i
        }
    }

    Section {
        title: Tr.t("details")
        ColumnLayout {
            Layout.fillWidth: true
            spacing: 0
            Toggle {
                Layout.fillWidth: true
                text: Tr.t("sortMatchCase")
                on: root.tool.matchCase
                onFlipped: v => root.tool.matchCase = v
            }
            Toggle {
                Layout.fillWidth: true
                text: Tr.t("sortTrim")
                on: root.tool.trim
                onFlipped: v => root.tool.trim = v
            }
            Toggle {
                Layout.fillWidth: true
                text: Tr.t("sortDropEmpty")
                on: root.tool.dropEmpty
                onFlipped: v => root.tool.dropEmpty = v
            }
            Toggle {
                Layout.fillWidth: true
                text: Tr.t("onlySelected")
                note: on && root.usable && app.doc.lines.selectedCount === 0 ? Tr.t("nothingSelected") : ""
                on: root.tool.onlySelected
                onFlipped: v => root.tool.onlySelected = v
            }
        }
    }

    Section {
        visible: root.tool.groups.length > 0 && root.tool.groupBy !== 0
        title: Tr.t("groupsFound", root.tool.groupCount)
        Column {
            id: groupList
            property int hot: -1
            Layout.fillWidth: true
            Repeater {
                model: root.tool.groups
                Item {
                    id: g
                    required property int index
                    required property var modelData
                    width: groupList.width
                    height: 30
                    Rectangle {
                        anchors.fill: parent
                        visible: over.hovered
                        color: Theme.raised
                    }
                    Rectangle {
                        width: 3
                        height: 18
                        anchors.verticalCenter: parent.verticalCenter
                        color: g.modelData.copies ? Theme.danger : Theme.group(g.index)
                    }
                    NeonText {
                        anchors.left: parent.left
                        anchors.leftMargin: 12
                        anchors.right: amount.left
                        anchors.rightMargin: 8
                        anchors.verticalCenter: parent.verticalCenter
                        text: g.modelData.name
                        elide: Text.ElideRight
                        font.pixelSize: 13
                    }
                    NeonText {
                        id: amount
                        anchors.right: parent.right
                        anchors.rightMargin: 6
                        anchors.verticalCenter: parent.verticalCenter
                        text: Tr.number(g.modelData.count)
                        color: Theme.muted
                        font.pixelSize: 13
                    }
                    HoverHandler {
                        id: over
                        onHoveredChanged: groupList.hot = hovered ? g.index : groupList.hot === g.index ? -1 : groupList.hot
                    }
                }
            }
        }
    }

    footer: [
        NeonButton {
            Layout.fillWidth: true
            Layout.topMargin: 14
            Layout.bottomMargin: 14
            implicitHeight: 46
            filled: true
            glyph: "sort"
            text: root.usable && !root.tool.changes && root.tool.before > 0 ? Tr.t("alreadySorted") : Tr.t("sortApply")
            enabled: root.usable && root.tool.changes
            font.pixelSize: 16
            onClicked: root.tool.apply()
        }
    ]
}
