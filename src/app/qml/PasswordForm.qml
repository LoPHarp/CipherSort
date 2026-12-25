// LoPHarp · CipherSort
import QtQuick
import QtQuick.Layouts
import QtQuick.Dialogs

// Everything needed to lock something: password twice, its strength, the
// generator, a key file and the cost level.
ColumnLayout {
    id: root
    property alias password: first.text
    property string keyFile
    property int level: app.level
    readonly property bool complete: first.text !== "" && first.text === second.text
    property bool compact: false // a password alone, for hidden lines
    signal accepted()

    readonly property real bits: first.text === "" ? 0 : app.cipher.bits(first.text)
    readonly property int grade: bits < 40 ? 0 : bits < 60 ? 1 : bits < 80 ? 2 : 3
    readonly property color gradeColor: [Theme.danger, Theme.amber, Theme.green, Theme.green][grade]

    function clear() {
        first.clear();
        second.clear();
        keyFile = "";
        first.shown = false;
        maker.visible = false;
    }
    function takeFocus() { first.forceActiveFocus(); }

    spacing: 10

    RowLayout {
        Layout.fillWidth: true
        spacing: 6
        SecretField {
            id: first
            Layout.fillWidth: true
            placeholderText: Tr.t("password")
            onAccepted: second.forceActiveFocus()
        }
        IconButton {
            Layout.preferredWidth: 40
            Layout.preferredHeight: 40
            glyph: "wand"
            accent: Theme.purple
            checked: maker.visible
            hint: Tr.t("makePassword")
            onClicked: maker.visible = !maker.visible
        }
    }

    // -- generator
    Rectangle {
        id: maker
        visible: false
        Layout.fillWidth: true
        implicitHeight: makerColumn.implicitHeight + 24
        color: Theme.bg
        border.color: Theme.alpha(Theme.purple, 0.5)
        property bool words: true
        property string made
        function renew() { made = words ? app.cipher.randomPhrase(length.value) : app.cipher.randomPassword(length.value, symbols.on); }
        onVisibleChanged: if (visible) renew(); else made = ""
        onWordsChanged: {
            length.value = words ? 6 : 20;
            renew();
        }

        ColumnLayout {
            id: makerColumn
            x: 12
            y: 12
            width: parent.width - 24
            spacing: 10
            Segments {
                Layout.fillWidth: true
                accent: Theme.purple
                options: [Tr.t("makeWords"), Tr.t("makeLetters")]
                current: maker.words ? 0 : 1
                onPicked: i => maker.words = i === 0
            }
            NeonText {
                Layout.fillWidth: true
                text: maker.made
                color: Theme.purple
                font.family: Theme.mono
                font.pixelSize: 15
                wrapMode: Text.WrapAnywhere
            }
            RowLayout {
                Layout.fillWidth: true
                spacing: 10
                Hint {
                    Layout.preferredWidth: 76
                    text: maker.words ? Tr.t("wordsCount", length.value) : Tr.t("lettersCount", length.value)
                }
                NeonSlider {
                    id: length
                    Layout.fillWidth: true
                    accent: Theme.purple
                    from: maker.words ? 4 : 12
                    to: maker.words ? 10 : 40
                    stepSize: 1
                    value: 6
                    onMoved: maker.renew()
                }
            }
            Toggle {
                id: symbols
                visible: !maker.words
                Layout.fillWidth: true
                accent: Theme.purple
                text: Tr.t("withSymbols")
                on: true
                onFlipped: v => {
                    on = v;
                    maker.renew();
                }
            }
            RowLayout {
                Layout.fillWidth: true
                spacing: 8
                NeonButton {
                    Layout.fillWidth: true
                    implicitHeight: 36
                    accent: Theme.purple
                    text: Tr.t("useIt")
                    onClicked: {
                        first.text = maker.made;
                        second.text = maker.made;
                        first.shown = true;
                    }
                }
                IconButton { glyph: "refresh"; accent: Theme.purple; hint: Tr.t("another"); onClicked: maker.renew() }
                IconButton { glyph: "copy"; accent: Theme.purple; hint: Tr.t("copy"); onClicked: app.copy(maker.made) }
            }
        }
    }

    SecretField {
        id: second
        Layout.fillWidth: true
        shown: first.shown
        placeholderText: Tr.t("passwordAgain")
        wrong: text !== "" && !first.text.startsWith(text)
        onAccepted: if (root.complete) root.accepted()
    }

    // -- strength
    ColumnLayout {
        Layout.fillWidth: true
        visible: first.text !== ""
        spacing: 6
        Row {
            Layout.fillWidth: true
            spacing: 3
            Repeater {
                model: 16
                Rectangle {
                    required property int index
                    width: (root.width - 45) / 16
                    height: 6
                    color: root.bits >= (index + 0.5) * 6.5 ? root.gradeColor : Theme.border
                    Behavior on color { enabled: app.animations; ColorAnimation { duration: 160 } }
                }
            }
        }
        Hint {
            Layout.fillWidth: true
            color: root.gradeColor
            text: Tr.t("crackTime", Tr.t("crack" + app.cipher.crackScale(root.bits, root.level), app.cipher.crackAmount(root.bits, root.level)))
        }
    }

    // -- key file
    RowLayout {
        visible: !root.compact
        Layout.fillWidth: true
        spacing: 6
        KeyFileRow {
            Layout.fillWidth: true
            path: root.keyFile
            onPicked: p => root.keyFile = p
        }
    }

    ColumnLayout {
        visible: !root.compact
        Layout.fillWidth: true
        spacing: 6
        Segments {
            Layout.fillWidth: true
            accent: Theme.purple
            options: [Tr.t("levelFast"), Tr.t("levelStrong"), Tr.t("levelMax")]
            current: root.level
            onPicked: i => app.level = i
        }
        Hint {
            Layout.fillWidth: true
            text: [Tr.t("levelFastNote"), Tr.t("levelStrongNote"), Tr.t("levelMaxNote")][root.level]
        }
    }
}
