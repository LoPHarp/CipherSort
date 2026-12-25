// LoPHarp · CipherSort
import QtQuick

// Short answers of the program, they leave by themselves
Item {
    id: root
    function show(kind, text) {
        for (let i = 0; i < list.count; ++i) {
            if (list.get(i).words === text) {
                list.setProperty(i, "times", list.get(i).times + 1);
                return;
            }
        }
        list.append({ kind: kind, words: text, times: 1 });
        if (list.count > 3)
            list.remove(0);
    }

    ListModel { id: list }
    Column {
        anchors.bottom: parent.bottom
        anchors.horizontalCenter: parent.horizontalCenter
        spacing: 8
        add: Transition { enabled: app.animations; NumberAnimation { properties: "opacity"; from: 0; to: 1; duration: 160 } }
        move: Transition { enabled: app.animations; NumberAnimation { properties: "y"; duration: 160; easing.type: Easing.OutCubic } }
        Repeater {
            model: list
            Rectangle {
                id: toast
                required property int index
                required property string kind
                required property string words
                required property int times
                onTimesChanged: life.restart()
                SequentialAnimation {
                    id: life
                    running: true
                    PauseAnimation { duration: toast.kind === "bad" ? 8000 : toast.kind === "info" ? 6000 : 3500 }
                    ScriptAction { script: list.remove(toast.index) }
                }
                readonly property color accent: kind === "good" ? Theme.green : kind === "bad" ? Theme.danger : Theme.cyan
                anchors.horizontalCenter: parent ? parent.horizontalCenter : undefined
                width: Math.min(root.width - 40, body.implicitWidth + 62)
                height: body.height + 24
                color: Theme.raised
                border.color: accent
                Glow { color: toast.accent; strength: 0.6 }
                Icon { x: 14; anchors.verticalCenter: parent.verticalCenter; name: toast.kind === "good" ? "pass" : toast.kind === "bad" ? "warning" : "info"; color: toast.accent }
                NeonText {
                    id: body
                    x: 42
                    y: 12
                    width: Math.min(implicitWidth, root.width - 102)
                    text: toast.words
                    wrapMode: Text.WordWrap
                }
                TapHandler { onTapped: list.remove(toast.index) }
            }
        }
    }
}
