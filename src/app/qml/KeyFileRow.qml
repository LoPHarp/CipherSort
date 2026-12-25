// LoPHarp · CipherSort
import QtQuick
import QtQuick.Dialogs

// Any file may serve as a second secret next to the password
Item {
    id: root
    property string path
    property bool wanted: false // the file being opened was locked with one
    signal picked(string path)

    implicitHeight: 40
    Rectangle {
        anchors.fill: parent
        color: Theme.bg
        border.color: root.path !== "" ? Theme.purple : root.wanted ? Theme.amber : hover.hovered ? Theme.faint : Theme.border
    }
    Icon {
        id: icon
        x: 12
        anchors.verticalCenter: parent.verticalCenter
        name: "key"
        color: root.path !== "" ? Theme.purple : root.wanted ? Theme.amber : Theme.muted
    }
    NeonText {
        anchors.left: icon.right
        anchors.leftMargin: 10
        anchors.right: clearButton.left
        anchors.verticalCenter: parent.verticalCenter
        elide: Text.ElideMiddle
        text: root.path !== "" ? root.path.split("/").pop() : root.wanted ? Tr.t("keyFileWanted") : Tr.t("keyFileAdd")
        color: root.path !== "" ? Theme.text : root.wanted ? Theme.amber : Theme.muted
    }
    HoverHandler { id: hover; cursorShape: Qt.PointingHandCursor }
    TapHandler { onTapped: dialog.open() }
    IconButton {
        id: clearButton
        visible: root.path !== ""
        anchors.right: parent.right
        anchors.rightMargin: 2
        anchors.verticalCenter: parent.verticalCenter
        glyph: "close"
        hint: Tr.t("keyFileForget")
        onClicked: root.picked("")
    }
    FileDialog {
        id: dialog
        title: Tr.t("keyFileAdd")
        onAccepted: root.picked(app.toPath(selectedFile))
    }
}
