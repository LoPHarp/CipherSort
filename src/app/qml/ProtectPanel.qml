// LoPHarp · CipherSort
import QtQuick
import QtQuick.Layouts

ToolPanel {
    id: root
    signal openCopyWanted()
    signal decryptWanted(var go)
    signal overwriteWanted(string target, var go)
    signal pathWanted(var go) // a new list has no name yet

    readonly property Document doc: app.doc
    readonly property int docState: doc ? doc.state : Document.Plain
    readonly property bool locked: doc !== null && doc.state === Document.Locked
    readonly property bool unlocked: doc !== null && doc.state === Document.Unlocked
    readonly property bool plain: doc !== null && doc.state === Document.Plain
    property bool changing: false // a new password for an open protected file

    title: Tr.t("protect")
    accent: locked || unlocked ? Theme.purple : Theme.green
    about: !doc ? Tr.t("protectNothing") : locked ? Tr.t("protectLocked") : unlocked ? Tr.t("protectUnlocked") : Tr.t("protectPlain")

    property bool keepOriginal: false

    onDocChanged: {
        keepOriginal = false;
        form.clear();
        changing = false;
    }
    onDocStateChanged: {
        form.clear();
        changing = false;
        linePassword.clear();
    }

    function go() {
        const run = target => {
            doc.protect(form.password, form.keyFile, form.level, target, !keepOriginal && plain);
            form.clear();
        };
        if (doc.path === "") {
            pathWanted(run);
            return;
        }
        const target = unlocked ? doc.path : doc.protectedPath();
        if (target !== doc.path && app.exists(target))
            overwriteWanted(target, () => run(target));
        else
            run(target);
    }

    // -- fingerprint of the bytes
    RowLayout {
        visible: root.doc !== null
        Layout.fillWidth: true
        spacing: 16
        Rectangle {
            Layout.preferredWidth: 134
            Layout.preferredHeight: 134
            color: Theme.bg
            border.color: root.locked ? Theme.purple : Theme.border
            BytePrint {
                id: fingerprint
                anchors.fill: parent
                anchors.margins: 3
                source: app.cipher
                low: Theme.alpha(root.locked ? Theme.purple : Theme.green, 0.07)
                high: root.locked ? Theme.purple : Theme.green
                onRenewed: {
                    if (app.animations)
                        renew.restart();
                    else
                        blend = 1;
                }
                NumberAnimation on blend {
                    id: renew
                    running: false
                    from: 0
                    to: 1
                    duration: 700
                    easing.type: Easing.InOutCubic
                }
            }
        }
        ColumnLayout {
            Layout.fillWidth: true
            spacing: 6
            NeonText {
                Layout.fillWidth: true
                text: root.locked ? Tr.t("printNoise") : Tr.t("printText")
                font.weight: Font.DemiBold
                color: root.locked ? Theme.purple : Theme.green
                wrapMode: Text.WordWrap
            }
            Hint {
                Layout.fillWidth: true
                text: root.locked ? Tr.t("printNoiseNote") : Tr.t("printTextNote")
            }
            Hint {
                Layout.fillWidth: true
                color: Theme.text
                text: Tr.t("printEntropy", Tr.decimal(app.cipher.entropy, 2))
            }
        }
    }

    // -- open protected file
    Section {
        visible: root.unlocked
        NeonButton {
            Layout.fillWidth: true
            accent: Theme.purple
            filled: true
            glyph: "lock"
            text: root.doc && root.doc.modified ? Tr.t("saveAndLock") : Tr.t("lockNow")
            onClicked: app.lockCurrent()
        }
        RowLayout {
            Layout.fillWidth: true
            spacing: 8
            NeonButton {
                Layout.fillWidth: true
                Layout.preferredWidth: 1
                accent: Theme.purple
                text: Tr.t("changePassword")
                onClicked: {
                    root.changing = !root.changing;
                    if (root.changing)
                        form.takeFocus();
                }
            }
            NeonButton {
                Layout.fillWidth: true
                Layout.preferredWidth: 1
                accent: Theme.amber
                text: Tr.t("openCopy")
                hint: Tr.t("openCopyHint")
                onClicked: root.openCopyWanted()
            }
        }
        NeonButton {
            Layout.fillWidth: true
            accent: Theme.danger
            glyph: "unlock"
            text: Tr.t("decrypt")
            enabled: root.doc !== null && !root.doc.busy
            onClicked: {
                const d = root.doc, run = () => d.unprotect();
                const target = d.unprotectedPath();
                root.decryptWanted(target !== d.path && app.exists(target) ? () => root.overwriteWanted(target, run) : run);
            }
        }
    }

    // -- a locked one
    Section {
        visible: root.locked && root.doc && !root.doc.oldFormat
        ColumnLayout {
            Layout.fillWidth: true
            spacing: 4
            Fact { name: Tr.t("factCipher"); value: "XChaCha20-Poly1305" }
            Fact { name: Tr.t("factKey"); value: root.doc ? Tr.t("factKeyValue", root.doc.keyMemory) : "" }
            Fact { name: Tr.t("factKeyFile"); value: root.doc && root.doc.needsKeyFile ? Tr.t("yes") : Tr.t("no") }
            Fact { name: Tr.t("factSize"); value: root.doc ? Tr.size(root.doc.fileSize) : "" }
        }
        NeonButton {
            Layout.fillWidth: true
            accent: Theme.purple
            glyph: "copy"
            text: Tr.t("copyArmored")
            hint: Tr.t("copyArmoredHint")
            onClicked: app.copyArmored()
        }
    }

    // -- lock with a password
    Section {
        visible: root.plain || root.changing
        title: root.changing ? Tr.t("newPassword") : ""
        PasswordForm {
            id: form
            Layout.fillWidth: true
            onAccepted: root.go()
        }
        Segments {
            visible: root.plain && root.doc.path !== ""
            Layout.fillWidth: true
            accent: Theme.purple
            options: [Tr.t("encryptThis"), Tr.t("encryptCopy")]
            current: root.keepOriginal ? 1 : 0
            onPicked: i => root.keepOriginal = i === 1
        }
        Hint {
            visible: root.plain && root.doc.path !== ""
            Layout.fillWidth: true
            text: root.keepOriginal ? Tr.t("encryptCopyNote") : Tr.t("removeOriginalNote")
        }
        NeonButton {
            Layout.fillWidth: true
            implicitHeight: 46
            filled: true
            accent: Theme.purple
            glyph: "lock"
            font.pixelSize: 16
            text: root.changing ? Tr.t("applyPassword") : Tr.t("encrypt")
            enabled: form.complete && root.doc && !root.doc.busy
            onClicked: root.go()
        }
        Hint {
            Layout.fillWidth: true
            visible: root.plain
            text: root.doc && root.doc.path !== "" ? Tr.t("willSaveAs", root.doc.protectedPath().split("/").pop()) : Tr.t("willAskWhere")
        }
        Hint {
            Layout.fillWidth: true
            color: Theme.amber
            text: Tr.t("noRecovery")
        }
    }

    // -- separate lines
    Section {
        visible: root.plain || root.unlocked
        title: Tr.t("hideTitle")
        Hint { Layout.fillWidth: true; text: Tr.t("hideAbout") }
        SecretField {
            id: linePassword
            objectName: "linePassword"
            Layout.fillWidth: true
            placeholderText: Tr.t("password")
        }
        RowLayout {
            Layout.fillWidth: true
            spacing: 8
            NeonButton {
                Layout.fillWidth: true
                Layout.preferredWidth: 1
                accent: Theme.purple
                enabled: linePassword.text !== "" && root.doc && root.doc.lines.selectedCount > 0 && !root.doc.busy
                text: root.doc && root.doc.lines.selectedCount > 0 ? Tr.t("hideLines", root.doc.lines.selectedCount) : Tr.t("hideNone")
                onClicked: root.doc.hideSelected(linePassword.text)
            }
            NeonButton {
                Layout.fillWidth: true
                Layout.preferredWidth: 1
                accent: Theme.green
                enabled: linePassword.text !== "" && (app.stats.hidden ?? 0) > 0 && !root.doc.busy
                text: Tr.t("revealLines")
                onClicked: root.doc.revealHidden(linePassword.text)
            }
        }
    }
}
