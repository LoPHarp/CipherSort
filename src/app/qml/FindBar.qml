// LoPHarp · CipherSort
import QtQuick
import QtQuick.Layouts

Rectangle {
    id: bar
    readonly property SearchTool tool: app.search
    property bool replacing: false
    signal closed()

    function start(withReplace) {
        replacing = withReplace;
        find.forceActiveFocus();
        find.selectAll();
    }

    Keys.onEscapePressed: closed()
    implicitHeight: rows.implicitHeight + 20
    color: Theme.panel
    Rectangle { anchors.bottom: parent.bottom; width: parent.width; height: 1; color: Theme.border }

    ColumnLayout {
        id: rows
        x: 14
        y: 10
        width: parent.width - 28
        spacing: 8
        RowLayout {
            Layout.fillWidth: true
            spacing: 4
            IconButton {
                glyph: bar.replacing ? "down" : "right"
                accent: Theme.amber
                hint: Tr.t("replace")
                onClicked: bar.replacing = !bar.replacing
            }
            NeonField {
                id: find
                Layout.fillWidth: true
                implicitHeight: 36
                accent: Theme.amber
                font.family: text === "" ? Theme.ui : Theme.mono
                placeholderText: Tr.t("find")
                wrong: bar.tool.error !== ""
                text: bar.tool.text
                onTextEdited: bar.tool.text = text
                rightPadding: marks.width + 12
                Keys.onPressed: e => {
                    e.accepted = true;
                    if (e.key === Qt.Key_Escape)
                        bar.closed();
                    else if (e.key === Qt.Key_Return || e.key === Qt.Key_Enter)
                        e.modifiers & Qt.ShiftModifier ? bar.tool.previous() : bar.tool.next();
                    else
                        e.accepted = false;
                }
                Row {
                    id: marks
                    anchors.right: parent.right
                    anchors.rightMargin: 4
                    anchors.verticalCenter: parent.verticalCenter
                    spacing: 2
                    component Mark: IconButton { width: 28; height: 28; size: 16; accent: Theme.amber }
                    Mark { glyph: "alphabet"; hint: Tr.t("findCase"); checked: bar.tool.matchCase; onClicked: bar.tool.matchCase = !bar.tool.matchCase }
                    Mark { glyph: "wholeWord"; hint: Tr.t("findWord"); checked: bar.tool.wholeWord; onClicked: bar.tool.wholeWord = !bar.tool.wholeWord }
                    Mark { glyph: "pattern"; hint: Tr.t("findPattern"); checked: bar.tool.pattern; onClicked: bar.tool.pattern = !bar.tool.pattern }
                }
            }
            NeonText {
                Layout.preferredWidth: 104
                horizontalAlignment: Text.AlignHCenter
                font.pixelSize: 13
                color: bar.tool.error !== "" ? Theme.danger : bar.tool.count ? Theme.amber : Theme.muted
                text: bar.tool.error !== "" ? Tr.t("findBroken") : bar.tool.text === "" ? "" : bar.tool.count ? Tr.t("findCount", bar.tool.current + 1, bar.tool.count) : Tr.t("findNone")
            }
            IconButton { glyph: "arrowUp"; accent: Theme.amber; hint: Tr.t("findPrevious"); enabled: bar.tool.count > 0; onClicked: bar.tool.previous() }
            IconButton { glyph: "arrowDown"; accent: Theme.amber; hint: Tr.t("findNext"); enabled: bar.tool.count > 0; onClicked: bar.tool.next() }
            IconButton { glyph: "filter"; accent: Theme.amber; hint: Tr.t("findOnly"); checked: bar.tool.onlyMatches; onClicked: bar.tool.onlyMatches = !bar.tool.onlyMatches }
            IconButton { glyph: "check"; hint: Tr.t("findSelect"); enabled: bar.tool.count > 0; onClicked: bar.tool.selectAll() }
            IconButton { glyph: "close"; hint: Tr.t("close"); onClicked: bar.closed() }
        }
        RowLayout {
            visible: bar.replacing
            Layout.fillWidth: true
            Layout.leftMargin: 40
            spacing: 8
            NeonField {
                id: with_
                Layout.fillWidth: true
                implicitHeight: 36
                accent: Theme.amber
                font.family: text === "" ? Theme.ui : Theme.mono
                placeholderText: Tr.t("replaceWith")
                Keys.onEscapePressed: bar.closed()
            }
            NeonButton {
                implicitHeight: 36
                accent: Theme.amber
                glyph: "replace"
                enabled: bar.tool.count > 0
                text: Tr.t("replaceAll")
                onClicked: {
                    const n = bar.tool.replaceAll(with_.text);
                    app.toast("good", Tr.t("replaced", n));
                }
            }
        }
    }
}
