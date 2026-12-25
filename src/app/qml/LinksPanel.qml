// LoPHarp · CipherSort
import QtQuick
import QtQuick.Layouts

ToolPanel {
    id: root
    readonly property LinkTool tool: app.links
    readonly property bool usable: app.doc !== null && app.doc.state !== Document.Locked
    signal manyWanted(int count, var go)

    title: Tr.t("links")
    accent: Theme.blue
    about: !usable || tool.total === 0 ? Tr.t("linksNone") : Tr.t("linksAbout", tool.total, tool.sites.length)

    function open() {
        const run = () => tool.openSelected();
        if (tool.selected > 15)
            manyWanted(tool.selected, run);
        else
            run();
    }

    Section {
        visible: root.usable && root.tool.total > 0
        title: Tr.t("linksSites")
        Column {
            id: sites
            Layout.fillWidth: true
            readonly property int most: root.tool.sites.length ? root.tool.sites[0].count : 1
            Repeater {
                model: root.tool.sites
                Item {
                    id: site
                    required property var modelData
                    width: sites.width
                    height: 34
                    Rectangle { anchors.fill: parent; color: Theme.raised; visible: over.hovered }
                    Rectangle {
                        anchors.bottom: parent.bottom
                        height: 2
                        width: Math.max(3, parent.width * site.modelData.count / sites.most)
                        color: Theme.alpha(Theme.blue, over.hovered ? 1 : 0.55)
                    }
                    NeonText {
                        anchors.left: parent.left
                        anchors.leftMargin: 8
                        anchors.right: amount.left
                        anchors.verticalCenter: parent.verticalCenter
                        text: site.modelData.site
                        elide: Text.ElideMiddle
                    }
                    NeonText {
                        id: amount
                        anchors.right: parent.right
                        anchors.rightMargin: 8
                        anchors.verticalCenter: parent.verticalCenter
                        text: Tr.number(site.modelData.count)
                        color: Theme.muted
                    }
                    HoverHandler { id: over; cursorShape: Qt.PointingHandCursor }
                    TapHandler { onTapped: root.tool.selectSite(site.modelData.site) }
                }
            }
        }
        Hint { Layout.fillWidth: true; text: Tr.t("linksPick") }
    }

    Section {
        visible: root.usable && root.tool.total > 0
        title: Tr.t("linksOpen")
        Choice {
            Layout.fillWidth: true
            accent: Theme.blue
            options: [Tr.t("browserSystem")].concat(root.tool.browsers)
            index: root.tool.browser + 1
            onPicked: i => root.tool.browser = i - 1
        }
        Toggle {
            Layout.fillWidth: true
            accent: Theme.blue
            enabled: root.tool.browser >= 0
            text: Tr.t("privately")
            note: root.tool.browser < 0 ? Tr.t("privatelyNote") : ""
            on: root.tool.privately
            onFlipped: v => root.tool.privately = v
        }
        RowLayout {
            Layout.fillWidth: true
            spacing: 10
            Hint { Layout.preferredWidth: 130; text: Tr.t("pauseBetween", Tr.decimal(root.tool.pause / 1000, 1)) }
            NeonSlider {
                Layout.fillWidth: true
                accent: Theme.blue
                from: 100
                to: 3000
                stepSize: 100
                value: root.tool.pause
                onMoved: root.tool.pause = value
            }
        }
    }

    Section {
        visible: root.usable && root.tool.total > 0
        title: Tr.t("linksMore")
        NeonButton {
            Layout.fillWidth: true
            accent: Theme.blue
            text: Tr.t("copyLinks")
            glyph: "copy"
            enabled: root.tool.selected > 0
            onClicked: app.copy(root.tool.selectedLinks())
        }
        NeonButton {
            Layout.fillWidth: true
            accent: Theme.blue
            text: Tr.t("cleanLinks")
            glyph: "wand"
            hint: Tr.t("cleanLinksHint")
            onClicked: app.edit("cleanLinks")
        }
    }

    footer: [
        NeonButton {
            visible: root.usable && root.tool.total > 0
            Layout.fillWidth: true
            Layout.topMargin: 14
            Layout.bottomMargin: 14
            implicitHeight: 46
            filled: true
            accent: Theme.blue
            font.pixelSize: 16
            readonly property bool going: root.tool.opening < root.tool.openingTotal
            glyph: going ? "stop" : "linkOut"
            text: going ? Tr.t("opening", root.tool.opening, root.tool.openingTotal) : root.tool.selected > 0 ? Tr.t("openLinks", root.tool.selected) : Tr.t("openLinksNone")
            enabled: going || root.tool.selected > 0
            onClicked: going ? root.tool.stop() : root.open()
        }
    ]
}
