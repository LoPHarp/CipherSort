// LoPHarp · CipherSort
import QtQuick
import QtQuick.Layouts

// The door of an encrypted file
Rectangle {
    id: card
    required property Document doc
    property string trouble
    signal protectAgain()

    function takeFocus() { password.forceActiveFocus(); }
    function go() {
        if (doc.busy || password.text === "" && doc.oldFormat === false)
            return;
        trouble = "";
        doc.unlock(password.text, keyRow.path);
    }
    function fail(text) {
        trouble = text;
        password.selectAll();
        password.forceActiveFocus();
        if (app.animations)
            shake.restart();
    }
    function clear() {
        password.clear();
        keyRow.path = "";
        trouble = "";
    }

    width: 460
    height: column.implicitHeight + 56
    color: Theme.alpha(Theme.panel, 0.97)
    border.color: Theme.purple
    Glow { color: Theme.purple; strength: 1 }

    onDocChanged: clear()
    onVisibleChanged: if (!visible) clear()

    transform: Translate { id: push }
    SequentialAnimation {
        id: shake
        NumberAnimation { target: push; property: "x"; to: -12; duration: 45 }
        NumberAnimation { target: push; property: "x"; to: 10; duration: 70 }
        NumberAnimation { target: push; property: "x"; to: -6; duration: 60 }
        NumberAnimation { target: push; property: "x"; to: 0; duration: 60 }
    }
    MouseArea { anchors.fill: parent } // clicks do not reach the bytes behind

    ColumnLayout {
        id: column
        x: 32
        y: 28
        width: parent.width - 64
        spacing: 14
        RowLayout {
            Layout.fillWidth: true
            spacing: 14
            Rectangle {
                implicitWidth: 48
                implicitHeight: 48
                color: Theme.alpha(Theme.purple, 0.14)
                border.color: Theme.purple
                Icon { anchors.centerIn: parent; name: "lock"; size: 26; color: Theme.purple }
            }
            ColumnLayout {
                Layout.fillWidth: true
                spacing: 3
                NeonText {
                    Layout.fillWidth: true
                    text: card.doc && card.doc.oldFormat ? Tr.t("oldFileTitle") : Tr.t("lockedTitle")
                    font.pixelSize: 19
                    font.weight: Font.DemiBold
                    wrapMode: Text.WordWrap
                }
                Hint {
                    Layout.fillWidth: true
                    text: Tr.titleOf(card.doc)
                    elide: Text.ElideMiddle
                    wrapMode: Text.NoWrap
                }
            }
        }
        Hint {
            Layout.fillWidth: true
            visible: card.doc !== null && card.doc.oldFormat
            color: Theme.amber
            text: Tr.t("oldFileNote")
        }
        SecretField {
            id: password
            Layout.fillWidth: true
            implicitHeight: 46
            font.pixelSize: 16
            enabled: card.doc && !card.doc.busy
            placeholderText: Tr.t("password")
            wrong: card.trouble !== ""
            onTextEdited: card.trouble = ""
            onAccepted: card.go()
        }
        KeyFileRow {
            id: keyRow
            visible: card.doc !== null && card.doc.needsKeyFile
            Layout.fillWidth: true
            wanted: card.doc !== null && card.doc.needsKeyFile
            onPicked: p => {
                path = p;
                card.trouble = "";
            }
        }
        Hint {
            Layout.fillWidth: true
            visible: card.trouble !== ""
            color: Theme.danger
            font.pixelSize: 13
            text: card.trouble
        }
        NeonButton {
            Layout.fillWidth: true
            implicitHeight: 46
            filled: true
            accent: Theme.green
            glyph: "unlock"
            font.pixelSize: 16
            enabled: card.doc && !card.doc.busy && (password.text !== "" || card.doc.oldFormat)
            text: card.doc && card.doc.busy ? Tr.t("unlocking") : Tr.t("unlock")
            onClicked: card.go()
        }
    }
}
