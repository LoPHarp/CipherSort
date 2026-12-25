// LoPHarp · CipherSort
import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Dialogs
import QtQuick.Layouts

ApplicationWindow {
    id: window
    property string tool: "sort"
    property bool sure: false // unsaved work was asked about
    readonly property bool narrow: width / Theme.zoom < 1180

    width: 1440
    height: 880
    minimumWidth: 980
    minimumHeight: 620
    visible: true
    flags: Qt.Window | Qt.FramelessWindowHint
    title: app.doc ? Tr.titleOf(app.doc) + " \u2013 CipherSort" : "CipherSort"
    color: Theme.bg

    // as large as asked, while the layout still fits into the window
    Binding { target: Theme; property: "zoom"; value: Math.max(0.8, Math.min(app.zoom, window.width / 900, window.height / 560)) }

    // hidden tools do no work
    Binding { target: app.sorting; property: "active"; value: window.tool === "sort" }
    Binding { target: app.cipher; property: "active"; value: window.tool === "protect" }
    Binding { target: app.links; property: "active"; value: window.tool === "links" }

    // a button that turns itself off drops the keyboard; the list picks it up
    onActiveFocusItemChanged: if (active && (activeFocusItem === null || activeFocusItem === contentItem || activeFocusItem.parent === null)) Qt.callLater(editor.takeFocus)

    function pick(name) { tool = tool === name ? "" : name; }
    function save() {
        if (app.doc)
            app.doc.save();
    }
    function saveAs(then) {
        saveDialog.then = then ?? null;
        saveDialog.currentFolder = app.doc.path !== "" ? app.toUrl(app.doc.path.substring(0, app.doc.path.lastIndexOf("/"))) : app.files.root !== "" ? app.toUrl(app.files.root) : saveDialog.currentFolder;
        if (app.doc.path !== "")
            saveDialog.selectedFile = app.toUrl(app.doc.path);
        saveDialog.open();
    }
    function closeTab(index) {
        const d = app.documents[index];
        if (!d)
            return;
        if (!d.modified || (d.path === "" && d.lines.count === 1 && d.lines.texts(0, 1)[0] === "")) {
            app.close(index);
            return;
        }
        app.currentIndex = index;
        ask.ask(Tr.t("unsavedTitle"), Tr.t("unsavedText", Tr.titleOf(d)), [
            { text: Tr.t("save"), accent: Theme.green, filled: true, run: () => {
                if (d.path === "") {
                    saveAs();
                } else {
                    d.saved.connect(() => app.close(app.documents.indexOf(d)));
                    d.save();
                }
            } },
            { text: Tr.t("dontSave"), accent: Theme.danger, run: () => app.close(app.documents.indexOf(d)) },
            { text: Tr.t("cancel") }
        ]);
    }

    onClosing: e => {
        if (sure || !app.hasUnsaved()) {
            app.saveSession();
            return;
        }
        e.accepted = false;
        ask.ask(Tr.t("quitTitle"), Tr.t("quitText"), [
            { text: Tr.t("stay"), accent: Theme.green, filled: true },
            { text: Tr.t("quitAnyway"), accent: Theme.danger, run: () => {
                window.sure = true;
                window.close();
            } }
        ]);
    }

    Connections {
        target: app
        function onToast(kind, text) { toasts.show(kind, text); }
        function onBinaryAdded() { window.tool = "batch"; }
        function onProblem(problem) {
            const d = app.doc;
            switch (problem) {
            case Document.Cancelled:
                return;
            case Document.NoPath:
                window.saveAs();
                return;
            case Document.ChangedOutside:
                ask.ask(Tr.t("changedTitle"), Tr.t("changedText", Tr.titleOf(d)), [
                    { text: Tr.t("overwrite"), accent: Theme.danger, run: () => d.save(true) },
                    { text: Tr.t("saveAs"), accent: Theme.green, filled: true, run: () => window.saveAs() },
                    { text: Tr.t("cancel") }
                ]);
                return;
            case Document.LettersLost:
                ask.ask(Tr.t("lettersTitle"), Tr.t("lettersText", d.encoding), [
                    { text: Tr.t("saveUtf8"), accent: Theme.green, filled: true, run: () => {
                        d.encoding = "UTF-8";
                        d.save();
                    } },
                    { text: Tr.t("saveAnyway"), accent: Theme.danger, run: () => d.save(true) },
                    { text: Tr.t("cancel") }
                ]);
                return;
            case Document.WouldExpose:
                ask.ask(Tr.t("exposeTitle"), Tr.t("exposeText"), [
                    { text: Tr.t("encrypt"), accent: Theme.purple, filled: true, run: () => window.tool = "protect" },
                    { text: Tr.t("saveOpen"), accent: Theme.danger, run: () => d.save(true) },
                    { text: Tr.t("cancel") }
                ]);
                return;
            }
            if (d && d.state === Document.Locked)
                editor.fail(problem);
            else
                toasts.show("bad", Tr.t("problem" + problem));
        }
        function onAutoLocked() { toasts.show("info", Tr.t("autoLocked")); }
    }

    Shortcut { sequences: [StandardKey.Open]; onActivated: openDialog.open() }
    Shortcut { sequences: [StandardKey.Save]; onActivated: window.save() }
    Shortcut { sequence: "Ctrl+Shift+S"; enabled: app.doc !== null && app.doc.state !== Document.Locked; onActivated: window.saveAs() }
    Shortcut { sequences: [StandardKey.New]; onActivated: app.newDocument() }
    Shortcut { sequence: "Ctrl+W"; enabled: app.doc !== null; onActivated: window.closeTab(app.currentIndex) }
    Shortcut { sequence: "Ctrl+F"; onActivated: editor.find(false) }
    Shortcut { sequence: "Ctrl+H"; onActivated: editor.find(true) }
    Shortcut { sequence: "F3"; onActivated: app.search.next() }
    Shortcut { sequence: "Shift+F3"; onActivated: app.search.previous() }
    Shortcut { sequence: "Ctrl+B"; onActivated: app.showFiles = !app.showFiles }
    Shortcut { sequence: "Ctrl+Q"; onActivated: window.close() }
    Shortcut { sequence: "Ctrl+Tab"; onActivated: app.currentIndex = (app.currentIndex + 1) % app.documents.length }
    Shortcut { sequence: "Ctrl+Shift+Tab"; onActivated: app.currentIndex = (app.currentIndex + app.documents.length - 1) % app.documents.length }
    Shortcut { sequences: ["Ctrl++", "Ctrl+="]; onActivated: app.zoom = Theme.zoom + 0.1 }
    Shortcut { sequence: "Ctrl+-"; onActivated: app.zoom = Theme.zoom - 0.1 }
    Shortcut { sequence: "Ctrl+0"; onActivated: app.zoom = 1.2 }
    Shortcut { sequences: [StandardKey.Undo]; enabled: app.doc !== null; onActivated: app.doc.undo() }
    Shortcut { sequences: [StandardKey.Redo, "Ctrl+Y"]; enabled: app.doc !== null; onActivated: app.doc.redo() }
    Shortcut {
        sequence: "Ctrl+L"
        enabled: app.doc !== null && app.doc.state !== Document.Locked
        onActivated: {
            if (app.doc.state === Document.Unlocked)
                app.lockCurrent();
            else
                window.tool = "protect";
        }
    }
    Repeater {
        model: ["sort", "protect", "links", "edit", "batch", "history", "settings"]
        Item {
            required property int index
            required property string modelData
            Shortcut { sequence: "Ctrl+" + (index + 1); onActivated: window.pick(modelData) }
        }
    }

    Item {
        id: stage
        width: window.width / Theme.zoom
        height: window.height / Theme.zoom
        scale: Theme.zoom
        transformOrigin: Item.TopLeft
        ColumnLayout {
            anchors.fill: parent
            spacing: 0
            TitleBar {
                Layout.fillWidth: true
                appWindow: window
                onCloseWanted: i => window.closeTab(i)
                onOpenWanted: openDialog.open()
            }
            RowLayout {
                Layout.fillWidth: true
                Layout.fillHeight: true
                spacing: 0
                Rectangle {
                    visible: app.showFiles && !(window.narrow && window.tool !== "")
                    Layout.fillHeight: true
                    Layout.preferredWidth: 250
                    color: Theme.panel
                    FilesPanel { anchors.fill: parent }
                    Rectangle { anchors.right: parent.right; width: 1; height: parent.height; color: Theme.border }
                }
                EditorView {
                    id: editor
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    onOpenWanted: openDialog.open()
                    onSaveWanted: window.save()
                    onToolWanted: name => window.tool = name
                }
                Rectangle {
                    visible: window.tool !== ""
                    Layout.fillHeight: true
                    Layout.preferredWidth: 380
                    color: Theme.panel
                    Rectangle { width: 1; height: parent.height; color: Theme.border }
                    SortPanel { anchors.fill: parent; visible: window.tool === "sort" }
                    ProtectPanel {
                        anchors.fill: parent
                        visible: window.tool === "protect"
                        onOpenCopyWanted: copyDialog.open()
                        onDecryptWanted: go => ask.ask(Tr.t("decryptTitle"), Tr.t("decryptText"), [
                            { text: Tr.t("decrypt"), accent: Theme.danger, run: go },
                            { text: Tr.t("cancel"), accent: Theme.cyan, filled: true }
                        ])
                        onPathWanted: go => {
                            lockDialog.go = go;
                            lockDialog.open();
                        }
                        onOverwriteWanted: (target, go) => ask.ask(Tr.t("existsTitle"), Tr.t("existsText", target.split("/").pop()), [
                            { text: Tr.t("replaceFile"), accent: Theme.danger, run: go },
                            { text: Tr.t("cancel"), accent: Theme.cyan, filled: true }
                        ])
                    }
                    LinksPanel {
                        anchors.fill: parent
                        visible: window.tool === "links"
                        onManyWanted: (n, go) => ask.ask(Tr.t("manyTitle", n), Tr.t("manyText"), [
                            { text: Tr.t("openAll"), accent: Theme.blue, filled: true, run: go },
                            { text: Tr.t("cancel") }
                        ], Theme.blue)
                    }
                    EditPanel { anchors.fill: parent; visible: window.tool === "edit" }
                    BatchPanel { anchors.fill: parent; visible: window.tool === "batch" }
                    HistoryPanel { anchors.fill: parent; visible: window.tool === "history" }
                    SettingsPanel { anchors.fill: parent; visible: window.tool === "settings" }
                }
                ToolRail {
                    Layout.fillHeight: true
                    current: window.tool
                    onPicked: name => window.pick(name)
                }
            }
            StatusBar { Layout.fillWidth: true }
        }
    }
    // Ctrl and the wheel change the size; a plain wheel goes on to the lists
    MouseArea {
        anchors.fill: parent
        acceptedButtons: Qt.NoButton
        onWheel: w => {
            if (w.modifiers & Qt.ControlModifier && w.angleDelta.y !== 0)
                app.zoom = Theme.zoom + (w.angleDelta.y > 0 ? 0.05 : -0.05);
            else
                w.accepted = false;
        }
    }

    DropArea {
        id: drop
        anchors.fill: parent
        // the batch panel takes its own files
        enabled: !(window.tool === "batch")
        onDropped: e => {
            if (e.hasUrls)
                app.openUrls(e.urls);
        }
        Rectangle {
            anchors.fill: parent
            visible: drop.containsDrag
            color: Theme.alpha(Theme.bg, 0.8)
            border.color: Theme.green
            border.width: 2
            NeonText { anchors.centerIn: parent; text: Tr.t("dropHere"); font.pixelSize: 26; font.weight: Font.DemiBold; color: Theme.green }
        }
    }
    Toasts {
        id: toasts
        parent: editor
        anchors.fill: parent
        anchors.bottomMargin: 22
        z: 5
    }
    Rectangle { anchors.fill: parent; color: "transparent"; border.color: Theme.border; visible: window.visibility !== Window.Maximized }
    ResizeHandles {
        anchors.fill: parent
        enabled: window.visibility !== Window.Maximized
        visible: enabled
        appWindow: window
    }

    AskDialog { id: ask }
    FileDialog {
        id: openDialog
        title: Tr.t("openFile")
        fileMode: FileDialog.OpenFiles
        onAccepted: app.openUrls(selectedFiles)
    }
    FileDialog {
        id: saveDialog
        property var then: null
        title: Tr.t("saveAs")
        fileMode: FileDialog.SaveFile
        onAccepted: {
            app.doc.saveAs(app.toPath(selectedFile));
            if (then)
                then();
        }
    }
    FileDialog {
        id: lockDialog
        property var go
        title: Tr.t("encrypt")
        fileMode: FileDialog.SaveFile
        defaultSuffix: "csort"
        nameFilters: ["CipherSort (*.csort)"]
        onAccepted: go(app.toPath(selectedFile))
    }
    FileDialog {
        id: copyDialog
        title: Tr.t("openCopy")
        fileMode: FileDialog.SaveFile
        onAccepted: app.doc.saveOpenCopy(app.toPath(selectedFile))
    }
}
