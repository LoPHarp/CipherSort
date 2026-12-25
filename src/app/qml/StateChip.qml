// LoPHarp · CipherSort
import QtQuick

// The state of a document in one word and one colour
Rectangle {
    id: root
    property Document doc
    readonly property bool locked: doc !== null && doc.state === Document.Locked
    readonly property bool open: doc !== null && doc.state === Document.Unlocked
    readonly property color accent: locked || open ? Theme.purple : Theme.green

    implicitWidth: row.implicitWidth + 20
    implicitHeight: 28
    color: Theme.alpha(accent, 0.12)
    border.color: Theme.alpha(accent, 0.8)
    Row {
        id: row
        anchors.centerIn: parent
        spacing: 7
        Icon { name: root.locked ? "lock" : root.open ? "unlock" : "text"; size: 15; color: root.accent; anchors.verticalCenter: parent.verticalCenter }
        ScrambleText {
            anchors.verticalCenter: parent.verticalCenter
            value: root.locked ? Tr.t("stateLocked") : root.open ? Tr.t("stateUnlocked") : Tr.t("statePlain")
            color: root.accent
            font.pixelSize: 13
            font.weight: Font.DemiBold
        }
    }
}
