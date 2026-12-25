// LoPHarp · CipherSort
import QtQuick
import QtQuick.Layouts

Rectangle {
    id: bar
    readonly property Document doc: app.doc
    readonly property bool usable: doc !== null && doc.state !== Document.Locked
    readonly property var stats: app.stats

    implicitHeight: 32
    color: Theme.panel
    Rectangle { width: parent.width; height: 1; color: Theme.border }

    component Fact: Hint {
        font.pixelSize: 12
        wrapMode: Text.NoWrap
        lineHeight: 1
        verticalAlignment: Text.AlignVCenter
    }
    RowLayout {
        anchors.fill: parent
        anchors.leftMargin: 16
        anchors.rightMargin: 16
        spacing: 20
        Fact { visible: bar.usable && bar.stats.lines !== undefined; text: Tr.t("lines", bar.stats.lines ?? 0); color: Theme.text }
        Fact { visible: bar.usable && (bar.stats.copies ?? 0) > 0; text: Tr.t("statCopies", bar.stats.copies ?? 0) }
        Fact { visible: bar.usable && (bar.stats.links ?? 0) > 0; text: Tr.t("statLinks", bar.stats.links ?? 0) }
        Fact { visible: bar.usable && (bar.stats.hidden ?? 0) > 0; text: Tr.t("statHidden", bar.stats.hidden ?? 0); color: Theme.purple }
        Fact { visible: bar.usable && bar.doc.lines.selectedCount > 1; text: Tr.t("statSelected", bar.usable ? bar.doc.lines.selectedCount : 0); color: Theme.cyan }
        Fact { visible: bar.doc !== null && !bar.usable; text: Tr.t("statLocked", bar.doc ? Tr.size(bar.doc.fileSize) : ""); color: Theme.purple }
        Item { Layout.fillWidth: true }
        Fact { visible: app.autoLock > 0 && bar.doc !== null && bar.doc.state === Document.Unlocked; text: Tr.t("statAutoLock", app.autoLock); color: Theme.purple }
        PickText {
            visible: bar.usable
            text: bar.usable ? bar.doc.encoding : ""
            options: app.encodings
            hint: Tr.t("encoding")
            onPicked: v => {
                // a file that was read wrong is read again, otherwise it will be written this way
                if (bar.doc.path !== "" && bar.doc.state === Document.Plain && !bar.doc.modified)
                    bar.doc.reopenAs(v);
                else
                    bar.doc.encoding = v;
            }
        }
        PickText {
            visible: bar.usable
            text: bar.usable ? bar.doc.lineEnd : ""
            options: ["LF", "CRLF", "CR"]
            hint: Tr.t("lineEnd")
            onPicked: v => bar.doc.lineEnd = v
        }
    }
}
