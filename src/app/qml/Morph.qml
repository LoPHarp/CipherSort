// LoPHarp · CipherSort
import QtQuick

// Encryption made visible: a wave runs down the screen and every line turns
// into the real bytes of the file through noise, or back into text.
Item {
    id: root
    property var before: []
    property var after: []
    property color from: Theme.green
    property color to: Theme.purple
    property real textX: 0
    property int rowHeight: 28
    property real wave: 0
    readonly property int depth: 7 // rows that boil at once
    signal finished()

    visible: run.running
    clip: true

    function play(was, becomes, fromColor, toColor) {
        before = was;
        after = becomes;
        from = fromColor;
        to = toColor;
        run.duration = 500 + Math.min(40, Math.max(was.length, becomes.length)) * 26;
        run.restart();
    }

    readonly property string noise: "0123456789ABCDEF#%&/<>*+="
    // the share of letters that already found their place grows with p
    function mix(a, b, p, seed) {
        const n = Math.round(a.length + (b.length - a.length) * p);
        let out = "";
        for (let i = 0; i < n; ++i) {
            const h = ((i * 7919 + seed * 104729) % 997) / 997;
            if (p < h * 0.55)
                out += a[i] ?? " ";
            else if (p > 0.45 + h * 0.55)
                out += b[i] ?? " ";
            else
                out += noise[Math.floor(Math.random() * noise.length)];
        }
        return out;
    }

    NumberAnimation {
        id: run
        target: root
        property: "wave"
        from: 0
        to: Math.ceil(root.height / root.rowHeight) + root.depth + 1
        onFinished: {
            root.before = [];
            root.after = [];
            root.finished();
        }
    }

    Repeater {
        model: run.running ? Math.ceil(root.height / root.rowHeight) + 1 : 0
        Rectangle {
            id: line
            required property int index
            readonly property real p: (root.wave - index) / root.depth
            y: index * root.rowHeight
            width: root.width
            height: root.rowHeight
            visible: p < 1
            color: p > 0 ? Qt.tint(Theme.bg, Theme.alpha(root.to, 0.22 * Math.sin(Math.PI * Math.min(1, p)))) : Theme.bg
            Text {
                x: root.textX
                width: parent.width - x - 14
                height: parent.height
                font.family: Theme.mono
                font.pixelSize: app.fontSize
                verticalAlignment: Text.AlignVCenter
                textFormat: Text.PlainText
                elide: Text.ElideRight
                maximumLineCount: 1
                color: line.p <= 0 ? root.from : line.p < 0.5 ? "#ffffff" : root.to
                text: line.p <= 0 ? root.before[line.index] ?? "" : root.mix((root.before[line.index] ?? "").substring(0, 160), (root.after[line.index] ?? "").substring(0, 160), line.p, line.index)
            }
        }
    }
    Rectangle { // the crest
        y: (root.wave - 1) * root.rowHeight
        width: root.width
        height: 2
        color: root.to
        Glow { color: root.to; strength: 1.4 }
    }
}
