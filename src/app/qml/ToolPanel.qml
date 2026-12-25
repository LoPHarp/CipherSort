// LoPHarp · CipherSort
import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

// The frame of every tool on the right: title, scrolled content, footer in place
Item {
    id: root
    property string title
    property string about
    property color accent: Theme.cyan
    default property alias content: inner.data
    property alias footer: foot.data

    transform: Translate { id: slide }
    onVisibleChanged: if (visible && app.animations) appear.restart()
    ParallelAnimation {
        id: appear
        NumberAnimation { target: root; property: "opacity"; from: 0; to: 1; duration: 220 }
        NumberAnimation { target: slide; property: "x"; from: 24; to: 0; duration: 220; easing.type: Easing.OutCubic }
    }

    NeonText {
        id: head
        x: 20
        y: 16
        text: root.title
        font.pixelSize: Theme.title
        font.weight: Font.DemiBold
        color: root.accent
    }
    Hint {
        id: under
        anchors.left: head.left
        anchors.top: head.bottom
        anchors.topMargin: text === "" ? 0 : 4
        width: root.width - 40
        height: text === "" ? 0 : implicitHeight
        text: root.about
    }
    Flickable {
        id: flick
        anchors.top: under.bottom
        anchors.topMargin: 14
        anchors.bottom: foot.top
        width: root.width
        contentHeight: inner.implicitHeight + 24
        boundsBehavior: Flickable.StopAtBounds
        clip: true
        ScrollBar.vertical: ThinBar {}

        ColumnLayout {
            id: inner
            x: 20
            y: 4
            width: flick.width - 40
            spacing: 18
        }
    }
    Rectangle {
        anchors.bottom: foot.top
        width: root.width
        height: 1
        color: Theme.border
        visible: foot.height > 0
    }
    ColumnLayout {
        id: foot
        anchors.bottom: parent.bottom
        x: 20
        width: root.width - 40
        spacing: 8
    }
}
