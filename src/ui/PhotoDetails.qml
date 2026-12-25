pragma ComponentBehavior: Bound

import QtQuick

// What the file and the camera say about the open photo, beside it or below it.
Item {
    id: info

    // The file name, then a label and its value on each line. Empty while a photo loads.
    required property string details
    required property string fileName
    required property bool loading
    required property bool shown
    required property bool animate
    required property bool compact
    required property real maxHeight
    readonly property string typeface: Qt.platform.os === "osx" ? "Avenir Next" : "Segoe UI"
    // Keeps the last photo's lines, and so the layout, until the next ones are read.
    property string lines
    readonly property string latest: details || (loading ? "" : fileName)
    readonly property var rows: lines.split("\n").slice(1).map(line => {
        const at = line.indexOf("  ");
        return [line.slice(0, at).toUpperCase(), line.slice(at + 2)];
    })

    signal closed

    onLatestChanged: {
        if (latest)
            lines = latest;
    }
    height: Math.min(maxHeight, column.height)
    visible: opacity > 0
    enabled: shown
    opacity: shown ? 1 : 0
    Accessible.role: Accessible.Grouping
    Accessible.name: qsTr("Photo information")
    Behavior on opacity {
        enabled: info.animate
        NumberAnimation {
            duration: 220
        }
    }

    // A click beside the photo closes the viewer, but not one on its details.
    MouseArea {
        anchors.fill: parent
    }
    Flickable {
        anchors.fill: parent
        contentHeight: column.height
        interactive: contentHeight > height
        boundsBehavior: Flickable.StopAtBounds
        clip: true

        Column {
            id: column
            width: parent.width
            opacity: info.latest ? 1 : 0
            Behavior on opacity {
                enabled: info.animate
                NumberAnimation {
                    duration: 120
                }
            }

            Item {
                width: parent.width
                height: info.compact ? 38 : 52
                Text {
                    objectName: "infoName"
                    anchors.verticalCenter: parent.verticalCenter
                    width: parent.width - 44
                    text: info.lines.split("\n")[0]
                    textFormat: Text.PlainText
                    elide: Text.ElideMiddle
                    color: "white"
                    font.family: info.typeface
                    font.pixelSize: info.compact ? 17 : 22
                    font.weight: Font.DemiBold
                }
                PhotoButton {
                    objectName: "infoClose"
                    anchors.right: parent.right
                    anchors.rightMargin: -10
                    anchors.verticalCenter: parent.verticalCenter
                    glyph: "close"
                    glyphSize: 16
                    hint: qsTr("Close")
                    onClicked: info.closed()
                }
            }
            Repeater {
                model: info.rows
                Item {
                    id: row
                    required property var modelData
                    required property int index
                    // A thin line stands above the file's lines, and above the camera's.
                    readonly property bool first: index === 0 || info.rows[index - 1][0] === "SIZE"
                    readonly property int lead: !first ? 0 : (index ? (info.compact ? 7 : 16) : 0) + (info.compact ? 4 : 8)
                    width: column.width
                    height: lead + Math.max(info.compact ? 24 : 33, value.height + 6)
                    Rectangle {
                        visible: row.first
                        y: row.lead - (info.compact ? 4 : 8)
                        width: parent.width
                        height: 1
                        color: "#40ffffff"
                    }
                    Text {
                        id: label
                        anchors.baseline: value.baseline
                        text: row.modelData[0]
                        textFormat: Text.PlainText
                        color: "#d9ffffff"
                        font.family: info.typeface
                        font.pixelSize: 11
                        font.weight: Font.DemiBold
                        font.letterSpacing: 1.4
                    }
                    TextEdit {
                        id: value
                        y: row.lead + ((info.compact ? 24 : 33) - font.pixelSize * 1.366) / 2
                        anchors.right: parent.right
                        width: parent.width - label.width - 20
                        readOnly: true
                        selectByMouse: true
                        horizontalAlignment: TextEdit.AlignRight
                        wrapMode: TextEdit.Wrap
                        text: row.modelData[1]
                        textFormat: TextEdit.PlainText
                        color: "white"
                        selectionColor: "#59ffffff"
                        font.family: info.typeface
                        font.pixelSize: info.compact ? 14 : 16
                        font.weight: Font.Medium
                        Accessible.name: row.modelData[0] + " " + text
                    }
                }
            }
        }
    }
}
