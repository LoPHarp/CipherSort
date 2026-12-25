// LoPHarp · CipherSort
pragma Singleton
import QtQuick

QtObject {
    // the family of Password Vault and ESP Audit
    readonly property color bg: "#050d0f"
    readonly property color panel: "#08161a"
    readonly property color raised: "#0d2228"
    readonly property color border: "#15463f"
    readonly property color text: "#d7fff0"
    readonly property color muted: "#7fb3a6"
    readonly property color faint: "#3f6b62"

    // colour tells the state, never decoration
    readonly property color green: "#4dff8a"   // open text, done
    readonly property color purple: "#a874ff"  // encrypted
    readonly property color cyan: "#2de2e6"    // sorting, selection, focus
    readonly property color amber: "#ffb74d"   // think twice
    readonly property color danger: "#ff4d6d"  // goes away
    readonly property color blue: "#4aa8ff"
    readonly property color pink: "#ff6ec7"

    readonly property var groups: [cyan, green, "#b388ff", amber, blue, pink, "#c6ff4d", "#ff9e6d"]
    readonly property var wires: [cyan, "#b06bff"] // from the first line to the last

    readonly property string ui: "Tektur"
    readonly property string mono: "JetBrains Mono"
    readonly property string icons: "codicon"

    property real zoom: 1 // set by the window

    readonly property int small: 12
    readonly property int normal: 14
    readonly property int large: 17
    readonly property int title: 22
    readonly property int gap: 12

    function alpha(c, a) { return Qt.rgba(c.r, c.g, c.b, a) }
    function group(i) { return i < 0 ? muted : groups[i % groups.length] }
}
