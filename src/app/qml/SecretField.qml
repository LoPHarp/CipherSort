// LoPHarp · CipherSort
import QtQuick

NeonField {
    id: control
    property bool shown: false

    accent: Theme.purple
    rightPadding: 44
    echoMode: shown ? TextInput.Normal : TextInput.Password
    passwordCharacter: "\u25AA"
    font.family: text === "" ? Theme.ui : Theme.mono
    inputMethodHints: Qt.ImhSensitiveData | Qt.ImhNoPredictiveText | Qt.ImhNoAutoUppercase

    IconButton {
        anchors.right: parent.right
        anchors.rightMargin: 2
        anchors.verticalCenter: parent.verticalCenter
        glyph: control.shown ? "eyeOff" : "eye"
        accent: Theme.purple
        hint: control.shown ? Tr.t("hidePassword") : Tr.t("showPassword")
        onClicked: control.shown = !control.shown
    }
}
