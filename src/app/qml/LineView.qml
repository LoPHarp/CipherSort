// LoPHarp · CipherSort
import QtQuick
import QtQuick.Controls.Basic

// The list itself: selection with mouse and keyboard, editing in place
ListView {
    id: view
    required property Document doc
    property int cursor: 0
    property int editing: -1
    property int hoverRow: -1
    property int foundLine: -1
    property real motion: 1
    property real contentShift: 0 // the list may have scrolled while the lines were changing places

    readonly property LineModel lineModel: doc ? doc.lines : null
    readonly property bool cipher: lineModel !== null && lineModel.cipher
    readonly property int rowHeight: Math.round(app.fontSize * (cipher ? 1.7 : 2))
    readonly property int gutter: Math.max(3, String(lineModel ? lineModel.count : 0).length, cipher ? 6 : 0) * Math.ceil(app.fontSize * 0.62) + 30

    signal menuWanted(real x, real y)
    signal searchWanted()

    function show(row) { positionViewAtIndex(row, ListView.Contain); }
    function place(row, extend) {
        const r = Math.max(0, Math.min(count - 1, row));
        cursor = r;
        lineModel.click(r, false, extend);
        show(r);
    }
    function edit(row, caret) {
        if (cipher || row < 0 || row >= count || (doc && doc.busy))
            return;
        const kind = lineModel.data(lineModel.index(row, 0), LineModel.KindRole);
        if (kind === LineModel.Hidden)
            return;
        stopEditing();
        cursor = row;
        show(row);
        input.line = lineModel.lineAt(row);
        input.quiet = true;
        input.text = lineModel.texts(row, 1)[0] ?? "";
        input.quiet = false;
        editing = row;
        input.forceActiveFocus();
        input.cursorPosition = caret === undefined || caret < 0 ? input.length : Math.min(caret, input.length);
    }
    function stopEditing() {
        if (editing < 0)
            return;
        editing = -1;
        view.forceActiveFocus();
    }

    model: lineModel
    FontMetrics { id: letters; font.family: Theme.mono; font.pixelSize: app.fontSize }
    // as many bytes as fit, eight at a time: "00 " each and a gap after eight
    readonly property int fits: Math.max(1, Math.floor((width - gutter - 30) / letters.averageCharacterWidth / 25)) * 8
    Binding { target: view.lineModel; property: "bytesPerRow"; value: view.fits; when: view.lineModel !== null && view.width > 200 }
    clip: true
    focus: true
    reuseItems: true
    boundsBehavior: Flickable.StopAtBounds
    keyNavigationEnabled: false
    onCurrentIndexChanged: currentIndex = -1 // the list keeps its own cursor, no row may take the keyboard
    highlightFollowsCurrentItem: false
    activeFocusOnTab: true
    ScrollBar.vertical: ThinBar { accent: view.cipher ? Theme.alpha(Theme.purple, 0.7) : Theme.faint }
    delegate: LineRow {}

    onEditingChanged: if (editing < 0) input.focus = false // or the list would give the focus back to it
    onDocChanged: {
        editing = -1;
        cursor = 0;
        motion = 1;
    }

    property real keepY: 0
    Connections {
        target: view.lineModel
        function onModelAboutToBeReset() {
            view.keepY = view.contentY;
            view.editing = -1;
        }
        function onModelReset() {
            view.contentY = Math.max(0, Math.min(view.keepY, view.count * view.rowHeight - view.height));
            view.cursor = Math.max(0, Math.min(view.cursor, view.count - 1));
        }
        function onMotionStarted() {
            view.contentShift = view.contentY - view.keepY;
            if (app.animations) {
                flight.restart();
            } else {
                view.motion = 1;
                view.lineModel.forgetMotion();
            }
        }
    }
    NumberAnimation {
        id: flight
        target: view
        property: "motion"
        from: 0
        to: 1
        duration: 1100
        onFinished: view.lineModel.forgetMotion()
    }
    Connections {
        target: view.doc
        function onEditPlaced(line, cursor) { view.edit(view.lineModel.rowOf(line), cursor); }
    }

    Keys.onPressed: e => {
        if (cipher || !lineModel || editing >= 0)
            return;
        const shift = e.modifiers & Qt.ShiftModifier, ctrl = e.modifiers & Qt.ControlModifier, alt = e.modifiers & Qt.AltModifier;
        const page = Math.max(1, Math.floor(height / rowHeight) - 1);
        e.accepted = true;
        if (alt && (e.key === Qt.Key_Up || e.key === Qt.Key_Down)) {
            const by = e.key === Qt.Key_Up ? -1 : 1;
            doc.moveSelected(by);
            const first = lineModel.firstSelectedRow();
            if (first >= 0) {
                cursor = first;
                show(first);
            }
        } else if (e.key === Qt.Key_Down) {
            place(cursor + 1, shift);
        } else if (e.key === Qt.Key_Up) {
            place(cursor - 1, shift);
        } else if (e.key === Qt.Key_PageDown) {
            place(cursor + page, shift);
        } else if (e.key === Qt.Key_PageUp) {
            place(cursor - page, shift);
        } else if (e.key === Qt.Key_Home) {
            place(0, shift);
        } else if (e.key === Qt.Key_End) {
            place(count - 1, shift);
        } else if (e.key === Qt.Key_Space) {
            lineModel.click(cursor, true, false);
        } else if (e.key === Qt.Key_Return || e.key === Qt.Key_Enter || e.key === Qt.Key_F2) {
            edit(cursor);
        } else if (e.key === Qt.Key_Delete || (e.key === Qt.Key_Backspace && lineModel.selectedCount > 0)) {
            doc.removeSelected();
        } else if (e.key === Qt.Key_Escape) {
            lineModel.clearSelection();
        } else if (e.matches(StandardKey.SelectAll)) {
            lineModel.selectAll();
        } else if (ctrl && e.key === Qt.Key_I) {
            lineModel.invertSelection();
        } else if (e.matches(StandardKey.Copy)) {
            app.copy(doc.selectedText());
        } else if (e.matches(StandardKey.Cut)) {
            app.cut();
        } else if (e.matches(StandardKey.Paste)) {
            const at = lineModel.lineAt(cursor);
            app.paste(at < 0 ? 0 : at + 1);
        } else if (e.key === Qt.Key_Menu) {
            menuWanted(gutter + 20, (cursor + 1) * rowHeight - contentY);
        } else {
            e.accepted = false;
        }
    }

    // -- mouse; lies over the rows, the wheel falls through to the list
    MouseArea {
        id: mouse
        parent: view
        anchors.fill: parent
        anchors.rightMargin: 13
        enabled: !view.cipher
        hoverEnabled: true
        acceptedButtons: Qt.LeftButton | Qt.RightButton
        preventStealing: true
        property bool selecting: false
        function rowAt(y) { return Math.floor((y + view.contentY - view.originY) / view.rowHeight); }

        onPositionChanged: e => {
            const r = rowAt(e.y);
            view.hoverRow = r < view.count ? r : -1;
            if (selecting && r !== view.cursor) {
                view.cursor = Math.max(0, Math.min(view.count - 1, r));
                view.lineModel.dragTo(view.cursor);
            }
        }
        onExited: view.hoverRow = -1
        onPressed: e => {
            view.stopEditing();
            view.forceActiveFocus();
            const r = rowAt(e.y);
            if (r < 0 || r >= view.count) {
                view.lineModel.clearSelection();
                return;
            }
            view.cursor = r;
            if (e.button === Qt.RightButton) {
                if (!view.lineModel.data(view.lineModel.index(r, 0), LineModel.SelectedRole))
                    view.lineModel.click(r, false, false);
                view.menuWanted(e.x, e.y);
                return;
            }
            view.lineModel.click(r, e.modifiers & Qt.ControlModifier, e.modifiers & Qt.ShiftModifier);
            selecting = true;
        }
        onReleased: selecting = false
        onCanceled: selecting = false
        onDoubleClicked: e => {
            const r = rowAt(e.y);
            if (e.button === Qt.LeftButton && r >= 0 && r < view.count) {
                selecting = false;
                view.edit(r);
            }
        }
        Timer { // selecting past the edge scrolls the list
            interval: 30
            repeat: true
            running: mouse.selecting && (mouse.mouseY < 0 || mouse.mouseY > mouse.height)
            onTriggered: {
                const by = mouse.mouseY < 0 ? mouse.mouseY : mouse.mouseY - mouse.height;
                const top = Math.max(0, view.count * view.rowHeight - view.height);
                view.contentY = Math.max(0, Math.min(top, view.contentY + by * 0.6));
                view.cursor = Math.max(0, Math.min(view.count - 1, mouse.rowAt(Math.max(0, Math.min(mouse.height - 1, mouse.mouseY)))));
                view.lineModel.dragTo(view.cursor);
            }
        }
    }

    // -- buttons of the line under the mouse
    IconButton {
        parent: view
        visible: view.hoverRow >= 0 && view.editing < 0 && view.motion >= 1 && !mouse.selecting
                 && view.lineModel !== null && view.lineModel.data(view.lineModel.index(view.hoverRow, 0), LineModel.KindRole) === LineModel.HasLink
        x: view.width - width - 18
        y: view.hoverRow * view.rowHeight - view.contentY + (view.rowHeight - height) / 2
        width: 32
        height: Math.min(32, view.rowHeight)
        glyph: "linkOut"
        accent: Theme.blue
        checked: true
        hint: Tr.t("openLink")
        onClicked: app.links.openLine(view.lineModel.lineAt(view.hoverRow))
    }

    // -- the line being edited
    Rectangle {
        parent: view
        visible: view.editing >= 0
        x: view.gutter
        y: view.editing * view.rowHeight - view.contentY
        width: view.width - x - 14
        height: Math.max(view.rowHeight, input.contentHeight + 8)
        color: Theme.panel
        border.color: Theme.green
        Glow { color: Theme.green; strength: 0.6 }
        TextEdit {
            id: input
            property int line: -1
            property bool quiet: false
            x: 14
            y: (view.rowHeight - app.fontSize * 1.32) / 2 - 1
            width: parent.width - 28
            color: Theme.text
            font.family: Theme.mono
            font.pixelSize: app.fontSize
            wrapMode: TextEdit.WrapAnywhere
            textFormat: TextEdit.PlainText
            selectByMouse: true
            selectionColor: Theme.alpha(Theme.cyan, 0.35)
            selectedTextColor: Theme.text
            cursorDelegate: Rectangle {
                width: 2
                color: Theme.green
                visible: input.cursorVisible
            }
            onTextChanged: {
                if (quiet || view.editing < 0)
                    return;
                const at = text.indexOf("\n");
                if (at < 0) {
                    view.doc.setLine(line, text);
                    return;
                }
                // several lines pasted into one
                const head = text.substring(0, at), rest = text.substring(at + 1), here = line;
                view.editing = -1;
                view.doc.setLine(here, head);
                const added = view.doc.insertText(here + 1, rest);
                view.edit(view.lineModel.rowOf(here + added));
            }
            onActiveFocusChanged: if (!activeFocus && view.editing >= 0) view.editing = -1
            Keys.onPressed: e => {
                e.accepted = true;
                const row = view.editing;
                if (e.key === Qt.Key_Escape) {
                    view.stopEditing();
                } else if (e.key === Qt.Key_Return || e.key === Qt.Key_Enter) {
                    view.editing = -1;
                    view.doc.splitLine(line, cursorPosition);
                } else if (e.key === Qt.Key_Backspace && cursorPosition === 0 && selectedText === "" && line > 0 && !view.lineModel.filtered) {
                    view.editing = -1;
                    view.doc.joinWithPrevious(line);
                } else if (e.key === Qt.Key_Up && positionAt(cursorRectangle.x, cursorRectangle.y - 1) === cursorPosition && cursorRectangle.y < app.fontSize) {
                    view.edit(row - 1, cursorPosition);
                } else if (e.key === Qt.Key_Up && lineCount === 1) {
                    view.edit(row - 1, cursorPosition);
                } else if (e.key === Qt.Key_Down && cursorRectangle.y + cursorRectangle.height >= contentHeight - 2) {
                    view.edit(row + 1, cursorPosition);
                } else {
                    e.accepted = false;
                }
            }
        }
    }
}
