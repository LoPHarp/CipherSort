// LoPHarp · CipherSort
import QtQuick

// Two rings of a cipher disk, slowly turning against each other behind the list
Item {
    id: root
    property color color: Theme.green
    readonly property bool lively: app.animations && visible && Window.active
    implicitWidth: 560
    implicitHeight: 560

    component Ring: Canvas {
        id: ring
        property string letters
        property int count
        property color ink: root.color
        anchors.centerIn: parent
        height: width
        onInkChanged: requestPaint()
        onPaint: {
            const c = getContext("2d"), r = width / 2;
            c.reset();
            c.translate(r, r);
            c.strokeStyle = c.fillStyle = ink;
            c.font = "16px '" + Theme.mono + "'";
            c.textAlign = "center";
            c.textBaseline = "middle";
            for (const radius of [r - 2, r - 34]) {
                c.beginPath();
                c.arc(0, 0, radius, 0, 2 * Math.PI);
                c.stroke();
            }
            for (let i = 0; i < count; ++i) {
                c.fillText(letters[i % letters.length], 0, -(r - 18));
                c.beginPath();
                c.moveTo(0, -(r - 34));
                c.lineTo(0, -(r - 42));
                c.stroke();
                c.rotate(2 * Math.PI / count);
            }
        }
    }
    Ring {
        width: root.width
        letters: "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789"
        count: 36
        RotationAnimator on rotation { running: root.lively; loops: Animation.Infinite; from: 0; to: 360; duration: 120000 }
    }
    Ring {
        width: root.width - 100
        letters: "01#&*+=<>/?%LoPHarp"
        count: 30
        RotationAnimator on rotation { running: root.lively; loops: Animation.Infinite; from: 360; to: 0; duration: 90000 }
    }
}
