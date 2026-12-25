// LoPHarp · CipherSort
import QtQuick

// One line of the list. Flies in from its old place after a sort.
Item {
    id: row
    required property int index
    required property string text
    required property int line
    required property bool selected
    required property int kind
    required property var marks
    required property int fromRow
    required property int group

    property var view: ListView.view // no type here: the list and its row may not name each other
    readonly property bool bytes: kind === LineModel.Bytes
    readonly property bool hidden: kind === LineModel.Hidden
    readonly property bool cursor: view.cursor === index && view.activeFocus && !bytes

    width: ListView.view.width
    height: view.rowHeight

    // -- flight: a little later for every next row, never from farther than a screen
    readonly property real t: {
        if (view.motion >= 1)
            return 1;
        const lag = Math.max(0, Math.min(1, (index * height - view.contentY) / view.height));
        const p = Math.max(0, Math.min(1, (view.motion - lag * 0.35) / 0.65));
        return 1 - Math.pow(1 - p, 4);
    }
    readonly property real away: fromRow < 0 ? 0 : Math.max(-view.height, Math.min(view.height, (fromRow - index) * height + view.contentShift))
    transform: Translate {
        y: row.away * (1 - row.t)
        x: row.fromRow < 0 ? -30 * (1 - row.t) : Math.sin(Math.PI * row.t) * (row.away > 0 ? 26 : row.away < 0 ? -10 : 0)
    }
    opacity: fromRow < 0 ? t : 1
    z: t < 1 && away > 0 ? 1 : 0

    Rectangle {
        anchors.fill: parent
        anchors.rightMargin: 1
        color: row.selected ? Theme.alpha(Theme.cyan, 0.17) : row.t < 1 && row.away !== 0 ? Qt.tint(Theme.bg, Theme.alpha(Theme.group(row.group), 0.16 * (1 - row.t)))
             : row.view.hoverRow === row.index && !row.bytes ? Theme.alpha(Theme.raised, 0.75) : "transparent"
    }
    Rectangle { // group
        visible: row.group >= 0
        x: row.view.gutter - 3
        width: 3
        height: parent.height
        color: Theme.group(row.group)
        opacity: 0.85
    }
    Text {
        width: row.view.gutter - 14
        height: parent.height
        text: row.bytes ? row.line.toString(16).toUpperCase().padStart(6, "0") : row.line + 1
        color: row.selected || row.cursor ? Theme.cyan : row.bytes ? Theme.alpha(Theme.purple, 0.45) : Theme.faint
        font.family: Theme.mono
        font.pixelSize: Math.max(11, app.fontSize - 2)
        horizontalAlignment: Text.AlignRight
        verticalAlignment: Text.AlignVCenter
        textFormat: Text.PlainText
    }

    // search marks lie under the text
    Repeater {
        model: row.marks.length / 2
        Rectangle {
            required property int index
            readonly property int start: row.marks[index * 2]
            readonly property bool now: row.view.foundLine === row.line
            x: words.x + metrics.advanceWidth(row.text.substring(0, start))
            y: 3
            width: Math.min(metrics.advanceWidth(row.text.substring(start, start + row.marks[index * 2 + 1])), row.width - x - 14)
            height: row.height - 6
            visible: width > 0
            color: Theme.alpha(Theme.amber, now ? 0.42 : 0.24)
            border.color: Theme.amber
            border.width: now ? 1 : 0
        }
    }
    FontMetrics { id: metrics; font: words.font }

    Icon {
        visible: row.hidden
        x: row.view.gutter + 14
        height: parent.height
        name: "lock"
        size: 16
        color: Theme.purple
    }
    Text {
        id: words
        x: row.view.gutter + (row.hidden ? 38 : 14)
        width: row.width - x - 14
        height: parent.height
        visible: row.view.editing !== row.index
        text: row.hidden ? Tr.t("hiddenLine") : row.text
        color: row.bytes || row.hidden ? Theme.purple : row.kind === LineModel.Header ? Theme.cyan : row.kind === LineModel.HasLink ? "#8fd0ff" : Theme.text
        font.family: row.hidden ? Theme.ui : Theme.mono
        font.pixelSize: app.fontSize
        font.bold: row.kind === LineModel.Header
        elide: Text.ElideRight
        verticalAlignment: Text.AlignVCenter
        textFormat: Text.PlainText
        maximumLineCount: 1
    }
    Rectangle { // keyboard cursor
        visible: row.cursor
        anchors.fill: parent
        anchors.leftMargin: row.view.gutter
        color: "transparent"
        border.color: Theme.alpha(Theme.cyan, 0.7)
    }
}
