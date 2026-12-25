// LoPHarp · CipherSort
import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

// One question, up to three answers. ask() shows it.
Popup {
    id: root
    property string title
    property string message
    property color accent: Theme.amber
    property var answers: [] // { text, accent, filled, run }

    function ask(newTitle, newText, newAnswers, newAccent) {
        title = newTitle;
        message = newText;
        answers = newAnswers;
        accent = newAccent ?? Theme.amber;
        open();
    }

    parent: Overlay.overlay
    anchors.centerIn: parent
    width: 520
    padding: 28
    scale: Theme.zoom
    modal: true
    focus: true
    closePolicy: Popup.CloseOnEscape
    Overlay.modal: Rectangle { color: Theme.alpha(Theme.bg, 0.72) }
    background: Rectangle {
        color: Theme.panel
        border.color: root.accent
        Glow { color: root.accent; strength: 1 }
    }
    contentItem: ColumnLayout {
        spacing: 14
        NeonText { Layout.fillWidth: true; text: root.title; font.pixelSize: 20; font.weight: Font.DemiBold; color: root.accent; wrapMode: Text.WordWrap }
        NeonText { Layout.fillWidth: true; text: root.message; color: Theme.text; wrapMode: Text.WordWrap; lineHeight: 1.25 }
        Flow {
            Layout.fillWidth: true
            Layout.topMargin: 8
            spacing: 10
            layoutDirection: Qt.RightToLeft
            Repeater {
                model: root.answers
                NeonButton {
                    required property var modelData
                    text: modelData.text
                    accent: modelData.accent ?? Theme.cyan
                    filled: modelData.filled ?? false
                    onClicked: {
                        root.close();
                        if (modelData.run)
                            modelData.run();
                    }
                }
            }
        }
    }
}
