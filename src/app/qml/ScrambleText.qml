// LoPHarp · CipherSort
import QtQuick

// Text that settles out of noise whenever it changes
NeonText {
    id: root
    property string value
    property bool still: !app.animations
    property real settled: 1

    readonly property string noise: "01<>/\\#%&*+=?ABCDEF"
    function mix(part) {
        let out = "";
        for (let i = 0; i < value.length; ++i)
            out += i < part * value.length || value[i] === " " ? value[i] : noise[Math.floor(Math.random() * noise.length)];
        return out;
    }
    function play() {
        if (!still && value.length)
            run.restart();
    }

    text: settled >= 1 ? value : mix(settled)
    onValueChanged: play()
    NumberAnimation {
        id: run
        target: root
        property: "settled"
        from: 0
        to: 1
        duration: 420
        easing.type: Easing.InOutQuad
    }
}
