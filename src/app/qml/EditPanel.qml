// LoPHarp · CipherSort
import QtQuick
import QtQuick.Layouts

ToolPanel {
    id: root
    readonly property bool usable: app.doc !== null && app.doc.state !== Document.Locked
    readonly property int chosen: usable ? app.doc.lines.selectedCount : 0
    readonly property bool part: onlySelected.on && chosen > 0
    function run(name, a, b) { app.edit(name, a ?? "", b ?? "", part); }

    title: Tr.t("edits")
    accent: Theme.green
    about: part ? Tr.t("editsSelected", chosen) : Tr.t("editsAll")

    component Actions: Flow {
        id: flow
        property var list: []
        Layout.fillWidth: true
        spacing: 6
        Repeater {
            model: flow.list
            Chip {
                required property var modelData
                accent: Theme.green
                enabled: root.usable
                text: Tr.t(modelData[1])
                onClicked: root.run(modelData[0])
            }
        }
    }

    Toggle {
        id: onlySelected
        Layout.fillWidth: true
        accent: Theme.green
        text: Tr.t("onlySelected")
        on: true
        note: on && root.chosen === 0 ? Tr.t("nothingSelected") : ""
        onFlipped: v => on = v
    }
    Section {
        title: Tr.t("editSpaces")
        Actions { list: [["trim", "editTrim"], ["spaces", "editCollapse"], ["empty", "editEmpty"]] }
    }
    Section {
        title: Tr.t("editCase")
        Actions { list: [["lower", "editLower"], ["upper", "editUpper"], ["sentence", "editSentence"]] }
    }
    Section {
        title: Tr.t("editLines")
        Actions { list: [["reverse", "editReverse"], ["number", "editNumber"]] }
    }
    Section {
        title: Tr.t("editKeep")
        Actions { list: [["links", "keepLinks"], ["emails", "keepEmails"], ["phones", "keepPhones"], ["numbers", "keepNumbers"]] }
        Hint { Layout.fillWidth: true; text: Tr.t("editKeepNote") }
    }
    Section {
        title: Tr.t("editRepair")
        Actions { list: [["pdf", "editPdf"], ["cleanLinks", "cleanLinks"]] }
    }
    Section {
        title: Tr.t("editAround")
        RowLayout {
            Layout.fillWidth: true
            spacing: 8
            NeonField { id: before; Layout.fillWidth: true; Layout.preferredWidth: 1; placeholderText: Tr.t("textBefore") }
            NeonField { id: after; Layout.fillWidth: true; Layout.preferredWidth: 1; placeholderText: Tr.t("textAfter") }
        }
        RowLayout {
            Layout.fillWidth: true
            spacing: 8
            readonly property bool ready: root.usable && (before.text !== "" || after.text !== "")
            NeonButton {
                Layout.fillWidth: true
                Layout.preferredWidth: 1
                accent: Theme.green
                enabled: parent.ready
                text: Tr.t("addAround")
                onClicked: root.run("around", before.text, after.text)
            }
            NeonButton {
                Layout.fillWidth: true
                Layout.preferredWidth: 1
                accent: Theme.green
                enabled: parent.ready
                text: Tr.t("cutAround")
                onClicked: root.run("cutAround", before.text, after.text)
            }
        }
    }
    Section {
        title: Tr.t("editSplitJoin")
        RowLayout {
            Layout.fillWidth: true
            spacing: 8
            NeonField {
                id: mark
                Layout.preferredWidth: 76
                text: ","
                font.family: Theme.mono
                horizontalAlignment: Text.AlignHCenter
                Accessible.name: Tr.t("separator")
            }
            NeonButton {
                Layout.fillWidth: true
                Layout.preferredWidth: 1
                accent: Theme.green
                enabled: root.usable && mark.text !== ""
                text: Tr.t("splitBy")
                onClicked: root.run("split", mark.text)
            }
            NeonButton {
                Layout.fillWidth: true
                Layout.preferredWidth: 1
                accent: Theme.green
                enabled: root.usable
                text: Tr.t("joinWith")
                onClicked: root.run("join", mark.text)
            }
        }
        Hint { Layout.fillWidth: true; text: Tr.t("separatorNote") }
    }
}
