// LoPHarp · CipherSort
import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

// Tabs live in the title bar, the rest of it moves the window
Rectangle {
    id: bar
    required property var appWindow
    readonly property bool maximized: appWindow.visibility === Window.Maximized
    signal closeWanted(int index)
    signal openWanted()

    function toggleMaximize() {
        if (maximized)
            appWindow.showNormal();
        else
            appWindow.showMaximized();
    }

    implicitHeight: 46
    color: Theme.panel
    Rectangle { anchors.bottom: parent.bottom; width: parent.width; height: 1; color: Theme.border }

    Item {
        anchors.fill: parent
        DragHandler {
            target: null
            grabPermissions: PointerHandler.CanTakeOverFromAnything
            onActiveChanged: if (active) bar.appWindow.startSystemMove()
        }
        TapHandler { onDoubleTapped: bar.toggleMaximize() }
    }

    RowLayout {
        anchors.fill: parent
        spacing: 0
        IconButton {
            Layout.leftMargin: 8
            glyph: "sidebar"
            checked: false
            hint: Tr.t("showFiles") + "  Ctrl+B"
            onClicked: app.showFiles = !app.showFiles
        }
        Image {
            Layout.leftMargin: 8
            Layout.preferredWidth: 26
            Layout.preferredHeight: 26
            source: "qrc:/icons/ciphersort-64.png"
            sourceSize: Qt.size(52, 52)
            smooth: true
            mipmap: true
        }
        ScrambleText {
            id: logo
            Layout.leftMargin: 10
            value: "CipherSort"
            color: Theme.green
            font.pixelSize: 17
            font.weight: Font.Bold
            HoverHandler { onHoveredChanged: if (hovered) logo.play() }
        }

        NeonText { // the author's mark
            Layout.leftMargin: 6
            Layout.rightMargin: 18
            Layout.topMargin: 5
            text: "by LoPHarp"
            font.pixelSize: 11
            color: Theme.cyan
            opacity: 0.75
        }
        Timer { // now and then the name scrambles again
            interval: 20000
            repeat: true
            running: app.animations && bar.appWindow.active
            onTriggered: logo.play()
        }

        ListView {
            id: tabs
            Layout.fillHeight: true
            Layout.preferredWidth: contentWidth
            Layout.maximumWidth: bar.width - 580
            orientation: ListView.Horizontal
            model: app.documents
            clip: true
            boundsBehavior: Flickable.StopAtBounds
            currentIndex: app.currentIndex
            // a new tab gets its place only after the layout has settled
            function follow() { Qt.callLater(positionViewAtIndex, currentIndex, ListView.Contain); }
            onCurrentIndexChanged: follow()
            onContentWidthChanged: follow()
            onWidthChanged: follow()
            interactive: contentWidth > width
            delegate: Rectangle {
                id: tab
                required property int index
                required property var modelData
                readonly property bool current: index === app.currentIndex
                readonly property color accent: modelData.state === Document.Plain ? Theme.green : Theme.purple
                width: Math.min(230, name.implicitWidth + 78)
                height: tabs.height
                color: current ? Theme.bg : over.hovered ? Theme.raised : "transparent"
                Rectangle { visible: tab.current; width: parent.width; height: 2; color: tab.accent }
                Rectangle { anchors.right: parent.right; width: 1; height: parent.height; color: Theme.border }
                Rectangle { visible: tab.current; anchors.bottom: parent.bottom; width: parent.width - 1; height: 1; color: Theme.bg }
                Icon {
                    id: kind
                    x: 12
                    anchors.verticalCenter: parent.verticalCenter
                    name: tab.modelData.state === Document.Locked ? "lock" : tab.modelData.state === Document.Unlocked ? "unlock" : "file"
                    size: 16
                    color: tab.accent
                }
                NeonText {
                    id: name
                    anchors.left: kind.right
                    anchors.leftMargin: 8
                    anchors.right: shut.left
                    anchors.verticalCenter: parent.verticalCenter
                    text: Tr.titleOf(tab.modelData)
                    elide: Text.ElideRight
                    font.pixelSize: 13
                    color: tab.current ? Theme.text : Theme.muted
                }
                HoverHandler { id: over }
                TapHandler { onTapped: app.currentIndex = tab.index }
                TapHandler { acceptedButtons: Qt.MiddleButton; onTapped: bar.closeWanted(tab.index) }
                IconButton {
                    id: shut
                    anchors.right: parent.right
                    anchors.rightMargin: 6
                    anchors.verticalCenter: parent.verticalCenter
                    width: 28
                    height: 28
                    size: 15
                    // a dot while there is something to lose, a cross under the mouse
                    glyph: tab.modelData.modified && !over.hovered ? "" : "close"
                    accent: Theme.danger
                    hint: Tr.t("closeTab")
                    onClicked: bar.closeWanted(tab.index)
                    Rectangle {
                        visible: tab.modelData.modified && !over.hovered
                        anchors.centerIn: parent
                        width: 8
                        height: 8
                        rotation: 45
                        color: Theme.amber
                    }
                }
                Tip { visible: over.hovered && !shut.hovered && tab.modelData.path !== ""; text: tab.modelData.path }
            }
        }
        IconButton { Layout.leftMargin: 6; glyph: "add"; accent: Theme.green; hint: Tr.t("newList") + "  Ctrl+N"; onClicked: app.newDocument() }
        IconButton { glyph: "folderOpen"; accent: Theme.green; hint: Tr.t("openFile") + "  Ctrl+O"; onClicked: bar.openWanted() }
        Item { Layout.fillWidth: true }

        component WindowButton: AbstractButton {
            id: control
            property string kind
            property color hot: Theme.raised
            implicitWidth: 48
            implicitHeight: 45
            Layout.alignment: Qt.AlignTop
            hoverEnabled: true
            focusPolicy: Qt.NoFocus
            Accessible.name: text
            background: Rectangle { color: control.hovered ? control.hot : "transparent" }
            contentItem: Item {
                readonly property color ink: control.hovered ? "white" : Theme.text
                Rectangle { visible: control.kind === "min"; anchors.centerIn: parent; width: 12; height: 2; color: parent.ink }
                Rectangle { visible: control.kind === "max"; anchors.centerIn: parent; width: 12; height: 12; color: "transparent"; border.width: 2; border.color: parent.ink }
                Rectangle { visible: control.kind === "restore"; x: 20; y: 13; width: 10; height: 10; color: "transparent"; border.width: 2; border.color: parent.ink }
                Rectangle { visible: control.kind === "restore"; x: 16; y: 17; width: 10; height: 10; color: control.hovered ? control.hot : Theme.panel; border.width: 2; border.color: parent.ink }
                Rectangle { visible: control.kind === "close"; anchors.centerIn: parent; width: 17; height: 2; rotation: 45; color: parent.ink }
                Rectangle { visible: control.kind === "close"; anchors.centerIn: parent; width: 17; height: 2; rotation: -45; color: parent.ink }
            }
        }
        WindowButton { kind: "min"; text: Tr.t("minimize"); onClicked: bar.appWindow.showMinimized() }
        WindowButton { kind: bar.maximized ? "restore" : "max"; text: Tr.t("maximize"); onClicked: bar.toggleMaximize() }
        WindowButton { kind: "close"; text: Tr.t("close"); hot: Theme.danger; onClicked: bar.appWindow.close() }
    }
}
