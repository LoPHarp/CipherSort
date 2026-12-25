// LoPHarp · CipherSort
import QtQuick
import QtQuick.Dialogs
import QtQuick.Layouts

ToolPanel {
    id: root
    readonly property Batch batch: app.batch
    readonly property bool onlyOpen: batch.encryptable === 0 && batch.decryptable > 0

    title: Tr.t("batch")
    accent: Theme.purple
    about: Tr.t("batchAbout")

    // -- drop zone
    Rectangle {
        Layout.fillWidth: true
        implicitHeight: root.batch.count ? 64 : 150
        color: drop.containsDrag ? Theme.alpha(Theme.purple, 0.18) : zone.hovered ? Theme.raised : Theme.bg
        border.color: drop.containsDrag ? Theme.purple : Theme.border
        Behavior on implicitHeight { enabled: app.animations; NumberAnimation { duration: 180; easing.type: Easing.OutCubic } }
        Column {
            anchors.centerIn: parent
            width: parent.width - 32
            spacing: 8
            Icon {
                visible: !root.batch.count
                name: "files"
                size: 34
                color: Theme.purple
                anchors.horizontalCenter: parent.horizontalCenter
            }
            NeonText {
                width: parent.width
                horizontalAlignment: Text.AlignHCenter
                wrapMode: Text.WordWrap
                text: root.batch.count ? Tr.t("batchMore") : Tr.t("batchDrop")
                color: drop.containsDrag ? Theme.text : Theme.muted
            }
        }
        HoverHandler { id: zone; enabled: !root.batch.running; cursorShape: Qt.PointingHandCursor }
        TapHandler { enabled: !root.batch.running; onTapped: pick.open() }
        DropArea {
            id: drop
            anchors.fill: parent
            enabled: !root.batch.running
            onDropped: e => {
                if (e.hasUrls)
                    root.batch.addUrls(e.urls);
            }
        }
        FileDialog {
            id: pick
            title: Tr.t("batchPick")
            fileMode: FileDialog.OpenFiles
            onAccepted: root.batch.addUrls(selectedFiles)
        }
    }

    // -- the files
    ColumnLayout {
        visible: root.batch.count > 0
        Layout.fillWidth: true
        spacing: 6
        RowLayout {
            Layout.fillWidth: true
            NeonText {
                Layout.fillWidth: true
                text: Tr.t("batchCount", root.batch.count, Tr.size(root.batch.totalSize))
                color: Theme.muted
                font.pixelSize: 13
            }
            IconButton {
                enabled: !root.batch.running
                glyph: "trash"
                accent: Theme.danger
                hint: Tr.t("batchClear")
                onClicked: root.batch.clear()
            }
        }
        ListView {
            Layout.fillWidth: true
            implicitHeight: Math.min(contentHeight, 300)
            clip: true
            model: root.batch
            boundsBehavior: Flickable.StopAtBounds
            delegate: Item {
                id: item
                required property int index
                required property string name
                required property double size
                required property bool encrypted
                required property int itemState
                required property double progress
                required property int problem
                required property string result
                width: ListView.view.width
                height: 48

                Rectangle { anchors.fill: parent; color: Theme.raised; visible: over.hovered }
                Rectangle {
                    anchors.bottom: parent.bottom
                    width: parent.width * (item.itemState === Batch.Finished ? 1 : item.progress)
                    height: 2
                    color: item.itemState === Batch.Failed ? Theme.danger : item.itemState === Batch.Finished && item.encrypted ? Theme.green : Theme.purple
                }
                Icon {
                    id: kind
                    x: 4
                    anchors.verticalCenter: parent.verticalCenter
                    name: item.itemState === Batch.Failed ? "error" : item.itemState === Batch.Finished ? "pass" : item.encrypted ? "lock" : "file"
                    color: item.itemState === Batch.Failed ? Theme.danger : item.itemState === Batch.Finished ? Theme.green : item.encrypted ? Theme.purple : Theme.muted
                }
                Column {
                    anchors.left: kind.right
                    anchors.leftMargin: 10
                    anchors.right: drop1.left
                    anchors.verticalCenter: parent.verticalCenter
                    spacing: 1
                    NeonText { width: parent.width; text: item.name; elide: Text.ElideMiddle; font.pixelSize: 13 }
                    Hint {
                        width: parent.width
                        elide: Text.ElideRight
                        wrapMode: Text.NoWrap
                        color: item.itemState === Batch.Failed ? Theme.danger : Theme.muted
                        text: item.itemState === Batch.Failed ? Tr.t("problem" + item.problem)
                            : item.itemState === Batch.Finished ? "\u2192 " + item.result.split("/").pop()
                            : item.itemState === Batch.Skipped ? Tr.t("batchSkipped") : Tr.size(item.size)
                    }
                }
                IconButton {
                    id: drop1
                    anchors.right: parent.right
                    anchors.verticalCenter: parent.verticalCenter
                    visible: !root.batch.running && over.hovered
                    glyph: "close"
                    size: 15
                    accent: Theme.danger
                    hint: Tr.t("batchRemove")
                    onClicked: root.batch.remove(item.index)
                }
                HoverHandler { id: over }
            }
        }
    }

    // -- the password
    Section {
        visible: root.batch.count > 0 && !root.batch.running && (root.batch.encryptable > 0 || root.batch.decryptable > 0)
        PasswordForm {
            id: form
            visible: !root.onlyOpen
            Layout.fillWidth: true
        }
        ColumnLayout {
            visible: root.onlyOpen
            Layout.fillWidth: true
            spacing: 10
            SecretField { id: openPassword; Layout.fillWidth: true; placeholderText: Tr.t("password") }
            KeyFileRow { id: openKey; Layout.fillWidth: true; onPicked: p => path = p }
        }
        Toggle {
            id: remove
            Layout.fillWidth: true
            accent: Theme.danger
            text: Tr.t("removeOriginals")
            note: on ? Tr.t("removeOriginalNote") : ""
            onFlipped: v => on = v
        }
    }

    footer: [
        NeonButton {
            visible: root.batch.running
            Layout.fillWidth: true
            Layout.topMargin: 14
            Layout.bottomMargin: 14
            implicitHeight: 46
            accent: Theme.danger
            glyph: "stop"
            text: Tr.t("batchStop", root.batch.done, root.batch.count)
            onClicked: root.batch.cancel()
        },
        RowLayout {
            visible: !root.batch.running && (root.batch.encryptable > 0 || root.batch.decryptable > 0)
            Layout.fillWidth: true
            Layout.topMargin: 14
            Layout.bottomMargin: 14
            spacing: 8
            NeonButton {
                visible: root.batch.encryptable > 0
                Layout.fillWidth: true
                Layout.preferredWidth: 1
                implicitHeight: 46
                filled: true
                accent: Theme.purple
                glyph: "lock"
                enabled: form.complete
                text: Tr.t("batchEncrypt", root.batch.encryptable)
                onClicked: {
                    root.batch.encrypt(form.password, form.keyFile, form.level, remove.on);
                    form.clear();
                }
            }
            NeonButton {
                visible: root.batch.decryptable > 0
                Layout.fillWidth: true
                Layout.preferredWidth: 1
                implicitHeight: 46
                filled: root.onlyOpen
                accent: Theme.green
                glyph: "unlock"
                enabled: root.onlyOpen ? openPassword.text !== "" : form.password !== ""
                text: Tr.t("batchDecrypt", root.batch.decryptable)
                onClicked: {
                    if (root.onlyOpen)
                        root.batch.decrypt(openPassword.text, openKey.path, remove.on);
                    else
                        root.batch.decrypt(form.password, form.keyFile, remove.on);
                    openPassword.clear();
                    form.clear();
                }
            }
        }
    ]
}
