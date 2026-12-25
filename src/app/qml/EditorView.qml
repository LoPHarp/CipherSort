// LoPHarp · CipherSort
import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

Item {
    id: root
    readonly property Document doc: app.doc
    readonly property bool locked: doc !== null && doc.state === Document.Locked
    readonly property color accent: doc === null ? Theme.border : doc.state === Document.Plain ? Theme.green : Theme.purple
    property alias finding: findBar.visible
    property alias list: view

    signal openWanted()
    signal saveWanted()
    signal toolWanted(string name)

    function find(replace) {
        if (!doc || locked)
            return;
        findBar.visible = true;
        findBar.start(replace);
    }
    function closeFind() {
        findBar.visible = false;
        app.search.close();
        view.forceActiveFocus();
    }
    function takeFocus() {
        if (locked)
            card.takeFocus();
        else if (findBar.visible)
            findBar.start(findBar.replacing);
        else if (doc)
            view.forceActiveFocus();
    }
    function fail(problem) { card.fail(Tr.t("problem" + problem)); }

    onDocChanged: {
        if (locked)
            findBar.visible = false;
        if (locked)
            Qt.callLater(card.takeFocus);
        else
            Qt.callLater(view.forceActiveFocus);
    }

    // -- encryption wave: remember what is on the screen before it changes
    property var shown: []
    Connections {
        target: root.doc
        function onCipherReady() { root.remember(); }
        function onBusyChanged() { if (root.doc.busy && root.locked) root.remember(); }
        function onLocked() { root.sweep(true); Qt.callLater(card.takeFocus); }
        function onUnlocked() { root.sweep(false); Qt.callLater(view.forceActiveFocus); }
    }
    function remember() {
        view.stopEditing();
        shown = view.lineModel.texts(Math.floor(view.contentY / view.rowHeight), Math.ceil(view.height / view.rowHeight) + 1);
    }
    function sweep(locking) {
        if (locking)
            findBar.visible = false;
        view.contentY = 0;
        view.cursor = 0;
        if (!app.animations)
            return;
        morph.rowHeight = view.rowHeight;
        morph.textX = view.gutter + 14;
        const now = view.lineModel.texts(0, Math.ceil(view.height / view.rowHeight) + 1);
        morph.play(shown, now, locking ? Theme.green : Theme.purple, locking ? Theme.purple : Theme.green);
        shown = [];
    }

    Item { // behind everything, half out of the corner
        anchors.fill: parent
        clip: true
        CipherRings {
            anchors.horizontalCenter: parent.right
            anchors.verticalCenter: parent.bottom
            anchors.horizontalCenterOffset: -90
            anchors.verticalCenterOffset: -90
            visible: app.animations
            color: root.doc === null || root.doc.state === Document.Plain ? Theme.green : Theme.purple
            opacity: 0.13
        }
    }

    StartPage {
        anchors.fill: parent
        visible: root.doc === null
        onOpenWanted: root.openWanted()
    }

    ColumnLayout {
        anchors.fill: parent
        visible: root.doc !== null
        spacing: 0

        // -- document bar
        Item {
            Layout.fillWidth: true
            implicitHeight: 52
            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 14
                anchors.rightMargin: 10
                spacing: 4
                StateChip { doc: root.doc; Layout.rightMargin: 8 }
                Hint {
                    Layout.fillWidth: true
                    font.pixelSize: 13
                    lineHeight: 1
                    wrapMode: Text.NoWrap
                    elide: Text.ElideMiddle
                    text: root.doc ? (root.doc.path !== "" ? app.shortPath(root.doc.path) : Tr.t("notSavedYet")) : ""
                }
                IconButton { visible: !root.locked; glyph: "discard"; hint: Tr.t("undo") + "  Ctrl+Z"; enabled: root.doc !== null && root.doc.canUndo; onClicked: root.doc.undo() }
                IconButton { visible: !root.locked; glyph: "redo"; hint: Tr.t("redo") + "  Ctrl+Y"; enabled: root.doc !== null && root.doc.canRedo; onClicked: root.doc.redo() }
                IconButton { visible: !root.locked; glyph: "search"; accent: Theme.amber; checked: findBar.visible; hint: Tr.t("find") + "  Ctrl+F"; onClicked: findBar.visible ? root.closeFind() : root.find(false) }
                IconButton { visible: !root.locked; glyph: "save"; accent: root.accent; hint: Tr.t("save") + "  Ctrl+S"; enabled: root.doc !== null && root.doc.modified && !root.doc.busy; onClicked: root.saveWanted() }
                IconButton {
                    visible: !root.locked
                    glyph: "lock"
                    accent: Theme.purple
                    hint: (root.doc && root.doc.state === Document.Unlocked ? Tr.t("lockNow") : Tr.t("encrypt")) + "  Ctrl+L"
                    onClicked: root.doc.state === Document.Unlocked ? app.lockCurrent() : root.toolWanted("protect")
                }
            }
        }
        Rectangle { // the line of state
            Layout.fillWidth: true
            implicitHeight: 2
            color: Theme.alpha(root.accent, 0.35)
            clip: true
            Rectangle {
                id: runner
                visible: root.doc !== null && root.doc.busy
                width: 160
                height: 2
                color: root.accent
                NumberAnimation on x {
                    running: runner.visible
                    loops: Animation.Infinite
                    from: -160
                    to: root.width
                    duration: 900
                }
            }
        }
        FindBar {
            id: findBar
            visible: false
            Layout.fillWidth: true
            onClosed: root.closeFind()
        }

        Item {
            Layout.fillWidth: true
            Layout.fillHeight: true
            LineView {
                id: view
                anchors.fill: parent
                doc: root.doc
                interactive: !root.locked || !morph.visible
                foundLine: app.search.currentLine
                opacity: root.locked && !morph.visible ? 0.55 : 1
                Behavior on opacity { enabled: app.animations; NumberAnimation { duration: 260 } }
                onMenuWanted: (x, y) => {
                    menu.x = Math.min(x, view.width - menu.width * Theme.zoom - 8);
                    menu.y = Math.max(0, Math.min(y, view.height - menu.height * Theme.zoom - 8));
                    menu.open();
                }
                LineMenu {
                    id: menu
                    doc: root.doc
                    view: view
                    onToolWanted: name => root.toolWanted(name)
                }
            }
            Hint {
                visible: root.doc !== null && !root.locked && view.count === 1 && root.doc.lines.texts(0, 1)[0] === "" && view.editing < 0
                x: view.gutter + 24
                y: view.rowHeight / 2 - height / 2
                font.pixelSize: 13
                text: Tr.t("emptyList")
            }
            Morph {
                id: morph
                anchors.fill: parent
                anchors.rightMargin: 12
            }
            LockCard {
                id: card
                visible: root.locked
                enabled: visible
                opacity: morph.visible ? 0 : 1
                anchors.centerIn: parent
                doc: root.doc
                Behavior on opacity { enabled: app.animations; NumberAnimation { duration: 260 } }
            }
        }
    }
    Connections {
        target: app.search
        function onJump(line) {
            const r = view.lineModel.rowOf(line);
            if (r < 0)
                return;
            view.cursor = r;
            view.positionViewAtIndex(r, ListView.Center);
        }
    }
}
