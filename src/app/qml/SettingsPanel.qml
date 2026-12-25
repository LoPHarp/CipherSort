// LoPHarp · CipherSort
import QtQuick
import QtQuick.Layouts

ToolPanel {
    id: root
    title: Tr.t("settings")

    readonly property var lockTimes: [0, 1, 5, 15, 30]
    readonly property var languages: ["ru", "uk", "en", "el"]

    Section {
        title: Tr.t("language")
        Segments {
            Layout.fillWidth: true
            options: ["Русский", "Українська", "English", "Ελληνικά"]
            current: root.languages.indexOf(i18n.language)
            onPicked: i => i18n.language = root.languages[i]
        }
    }
    Section {
        title: Tr.t("autoLock")
        Segments {
            Layout.fillWidth: true
            accent: Theme.purple
            options: [Tr.t("never"), Tr.t("minutes", 1), Tr.t("minutes", 5), Tr.t("minutes", 15), Tr.t("minutes", 30)]
            current: Math.max(0, root.lockTimes.indexOf(app.autoLock))
            onPicked: i => app.autoLock = root.lockTimes[i]
        }
        Hint { Layout.fillWidth: true; text: Tr.t("autoLockNote") }
    }
    Section {
        title: Tr.t("zoom", Math.round(app.zoom * 100))
        NeonSlider {
            Layout.fillWidth: true
            from: 0.8
            to: 2
            stepSize: 0.05
            value: app.zoom
            // on release: the slider must not move under the mouse while it is dragged
            onPressedChanged: if (!pressed) app.zoom = value
        }
        Hint { Layout.fillWidth: true; text: Tr.t("zoomNote") }
    }
    Section {
        title: Tr.t("fontSize", app.fontSize)
        NeonSlider {
            Layout.fillWidth: true
            from: 11
            to: 24
            stepSize: 1
            value: app.fontSize
            onMoved: app.fontSize = value
        }
    }
    Section {
        Toggle {
            Layout.fillWidth: true
            text: Tr.t("animations")
            note: Tr.t("animationsNote")
            on: app.animations
            onFlipped: v => app.animations = v
        }
        Toggle {
            Layout.fillWidth: true
            text: Tr.t("showFiles")
            on: app.showFiles
            onFlipped: v => app.showFiles = v
        }
    }
    Section {
        title: Tr.t("keys")
        Repeater {
            model: [["Ctrl+O", "keyOpen"], ["Ctrl+S", "keySave"], ["Ctrl+N", "keyNew"], ["Ctrl+W", "keyClose"], ["Ctrl+F", "keyFind"], ["Ctrl+H", "keyReplace"], ["Ctrl+L", "keyLock"], ["Ctrl + \u2212 0", "keyZoom"],
                    ["Enter, F2", "keyEdit"], ["Delete", "keyDelete"], ["Alt+\u2191 \u2193", "keyMove"], ["Ctrl+Z, Ctrl+Y", "keyUndo"], ["Ctrl+1\u20267", "keyTools"]]
            RowLayout {
                required property var modelData
                Layout.fillWidth: true
                NeonText { Layout.fillWidth: true; text: Tr.t(modelData[1]); font.pixelSize: 13; color: Theme.muted }
                Rectangle {
                    implicitWidth: combo.implicitWidth + 14
                    implicitHeight: 24
                    color: Theme.bg
                    border.color: Theme.border
                    NeonText { id: combo; anchors.centerIn: parent; text: modelData[0]; font.family: Theme.mono; font.pixelSize: 12 }
                }
            }
        }
    }
    Section {
        Hint { Layout.fillWidth: true; text: "CipherSort " + app.version + " \u00b7 LoPHarp" }
    }
}
