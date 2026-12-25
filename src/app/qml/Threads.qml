// LoPHarp · CipherSort
import QtQuick

// What the program does, drawn: a tangle becomes order, open text becomes a secret
Item {
    id: root
    readonly property bool lively: app.animations && visible && Window.active
    Loom {
        id: loom
        anchors.fill: parent
        colors: [Theme.green, Theme.cyan, Theme.blue, Theme.green, Theme.cyan]
        target: Theme.purple
        demo: 64
        NumberAnimation on progress {
            id: weave
            running: false
            from: 0
            to: 1
            duration: 1500
            easing.type: Easing.InOutCubic
        }
        NumberAnimation on pulse {
            running: root.lively
            loops: Animation.Infinite
            from: 0
            to: 1
            duration: 5200
        }
    }
    Component.onCompleted: if (app.animations) weave.start()
    Timer {
        interval: 9000
        repeat: true
        running: root.lively
        onTriggered: {
            loom.shuffle();
            weave.restart();
        }
    }
}
