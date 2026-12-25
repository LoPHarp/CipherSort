// LoPHarp · CipherSort
import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Dialogs
import QtQuick.Layouts

Item {
    id: root
    readonly property FileTree tree: app.files

    ColumnLayout {
        anchors.fill: parent
        spacing: 0
        RowLayout {
            Layout.fillWidth: true
            Layout.leftMargin: 14
            Layout.rightMargin: 6
            Layout.topMargin: 10
            spacing: 0
            NeonText {
                Layout.fillWidth: true
                text: root.tree.root !== "" ? root.tree.rootName : Tr.t("files")
                font.weight: Font.DemiBold
                font.pixelSize: 15
                elide: Text.ElideRight
            }
            IconButton { visible: root.tree.root !== ""; glyph: "up"; hint: Tr.t("folderUp"); onClicked: root.tree.up() }
            IconButton { glyph: "folderOpen"; hint: Tr.t("folderPick"); onClicked: folderDialog.open() }
        }
        NeonField {
            id: filter
            visible: root.tree.root !== ""
            Layout.fillWidth: true
            Layout.margins: 10
            implicitHeight: 36
            placeholderText: Tr.t("filesFilter")
            onTextEdited: root.tree.filter = text
            Keys.onEscapePressed: {
                clear();
                root.tree.filter = "";
            }
        }
        ListView {
            id: list
            visible: root.tree.root !== ""
            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true
            model: root.tree
            boundsBehavior: Flickable.StopAtBounds
            ScrollBar.vertical: ThinBar {}
            delegate: Item {
                id: row
                required property int index
                required property string name
                required property string path
                required property int depth
                required property bool folder
                required property bool open
                required property bool encrypted
                readonly property bool current: app.doc !== null && app.doc.path === path
                width: ListView.view.width
                height: 32
                Rectangle {
                    anchors.fill: parent
                    color: row.current ? Theme.alpha(row.encrypted ? Theme.purple : Theme.green, 0.12) : over.hovered ? Theme.raised : "transparent"
                }
                Rectangle { visible: row.current; width: 2; height: parent.height; color: row.encrypted ? Theme.purple : Theme.green }
                Icon {
                    id: arrow
                    x: 8 + row.depth * 14
                    width: 16
                    anchors.verticalCenter: parent.verticalCenter
                    visible: row.folder
                    name: row.open ? "down" : "right"
                    size: 15
                    color: Theme.muted
                }
                Icon {
                    id: kind
                    x: arrow.x + 18
                    anchors.verticalCenter: parent.verticalCenter
                    name: row.folder ? (row.open ? "folderOpen" : "folder") : row.encrypted ? "lock" : "file"
                    size: 17
                    color: row.encrypted ? Theme.purple : row.folder ? Theme.muted : Theme.green
                }
                NeonText {
                    anchors.left: kind.right
                    anchors.leftMargin: 8
                    anchors.right: parent.right
                    anchors.rightMargin: 14
                    anchors.verticalCenter: parent.verticalCenter
                    text: row.name
                    elide: Text.ElideRight
                    font.pixelSize: 13
                    color: row.current || over.hovered ? Theme.text : Theme.alpha(Theme.text, 0.82)
                }
                HoverHandler { id: over; cursorShape: Qt.PointingHandCursor }
                TapHandler { onTapped: row.folder ? root.tree.toggle(row.index) : app.open(row.path) }
            }
        }
        ColumnLayout {
            visible: root.tree.root === ""
            Layout.fillWidth: true
            Layout.margins: 14
            spacing: 12
            Hint { Layout.fillWidth: true; text: Tr.t("filesEmpty") }
            NeonButton { Layout.fillWidth: true; glyph: "folderOpen"; text: Tr.t("folderPick"); onClicked: folderDialog.open() }
        }
        Item { visible: root.tree.root === ""; Layout.fillHeight: true }
    }
    FolderDialog {
        id: folderDialog
        title: Tr.t("folderPick")
        onAccepted: root.tree.root = app.toPath(selectedFolder)
    }
}
