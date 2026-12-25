// LoPHarp · CipherSort
import QtQuick
import QtQuick.Controls.Basic

Menu {
    id: menu
    required property Document doc
    required property LineView view
    readonly property int chosen: doc && doc.lines ? doc.lines.selectedCount : 0
    signal toolWanted(string name)

    component Entry: MenuItem {
        id: entry
        property string glyph
        property string keys
        property color accent: Theme.cyan
        implicitWidth: 300
        implicitHeight: visible ? 36 : 0
        contentItem: Item {
            Icon { id: icon; x: 4; anchors.verticalCenter: parent.verticalCenter; name: entry.glyph; size: 16; color: entry.enabled ? entry.accent : Theme.faint }
            NeonText {
                anchors.left: icon.right
                anchors.leftMargin: 12
                anchors.right: combo.left
                anchors.verticalCenter: parent.verticalCenter
                text: entry.text
                elide: Text.ElideRight
                font.pixelSize: 13
                color: entry.enabled ? Theme.text : Theme.faint
            }
            Hint { id: combo; anchors.right: parent.right; anchors.verticalCenter: parent.verticalCenter; text: entry.keys; font.family: Theme.mono; font.pixelSize: 11 }
        }
        background: Rectangle { color: entry.highlighted && entry.enabled ? Theme.alpha(entry.accent, 0.16) : "transparent" }
    }
    component Line: MenuSeparator {
        contentItem: Rectangle { implicitHeight: 1; color: Theme.border }
        padding: 4
    }

    background: Rectangle {
        implicitWidth: 300
        color: Theme.panel
        border.color: Theme.cyan
    }
    padding: 4
    scale: Theme.zoom
    transformOrigin: Popup.TopLeft

    Entry { text: Tr.t("editLine"); glyph: "edit"; keys: "Enter"; accent: Theme.green; enabled: menu.chosen === 1; onTriggered: menu.view.edit(menu.view.cursor) }
    Entry { text: Tr.t("openLinksHere"); glyph: "linkOut"; accent: Theme.blue; enabled: app.links.selected > 0; onTriggered: menu.toolWanted("links") }
    Line {}
    Entry { text: Tr.t("copy"); glyph: "copy"; keys: "Ctrl+C"; enabled: menu.chosen > 0; onTriggered: app.copy(menu.doc.selectedText()) }
    Entry { text: Tr.t("cut"); glyph: "stop"; keys: "Ctrl+X"; enabled: menu.chosen > 0; onTriggered: app.cut() }
    Entry { text: Tr.t("pasteBelow"); glyph: "add"; keys: "Ctrl+V"; onTriggered: app.paste(menu.view.lineModel.lineAt(menu.view.cursor) + 1) }
    Entry { text: Tr.t("remove"); glyph: "trash"; keys: "Delete"; accent: Theme.danger; enabled: menu.chosen > 0; onTriggered: menu.doc.removeSelected() }
    Line {}
    Entry { text: Tr.t("selectAll"); glyph: "check"; keys: "Ctrl+A"; onTriggered: menu.view.lineModel.selectAll() }
    Entry { text: Tr.t("invertSelection"); glyph: "swap"; keys: "Ctrl+I"; onTriggered: menu.view.lineModel.invertSelection() }
    Line {}
    Entry { text: Tr.t("hideThese"); glyph: "lock"; accent: Theme.purple; enabled: menu.chosen > 0; onTriggered: menu.toolWanted("protect") }
}
