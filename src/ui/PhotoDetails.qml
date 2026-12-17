pragma ComponentBehavior: Bound

import QtQuick

Item {
    id: details

    required property string folderName
    required property string fileName
    required property int current
    required property int count
    required property bool compact
    required property color accent

    readonly property int gap: compact ? 9 : 16
    readonly property bool largeCount: count >= 10000
    readonly property int dot: fileName.lastIndexOf(".")
    readonly property string stem: dot > 0 ? fileName.slice(0, dot) : fileName
    readonly property string suffix: /[_-]?\d{3,}$/.exec(stem)?.[0] ?? ""

    implicitHeight: 40
    Accessible.role: Accessible.Grouping
    Accessible.name: qsTr("%1 of %2, %3, %4").arg(current).arg(count).arg(folderName).arg(fileName)

    Row {
        id: position
        objectName: "photoPosition"
        anchors.verticalCenter: parent.verticalCenter
        spacing: details.compact ? 4 : 6
        Text {
            id: number
            objectName: "photoNumber"
            text: String(details.current).padStart(2, "0")
            color: details.accent
            font.pixelSize: details.largeCount ? 16 : details.compact ? 23 : 28
            font.weight: Font.DemiBold
            font.letterSpacing: -1
            font.features: ({
                    "tnum": 1
                })
        }
        Text {
            anchors.baseline: number.baseline
            text: qsTr("of")
            color: "#bbffffff"
            font.family: Qt.platform.os === "osx" ? "Baskerville" : "Georgia"
            font.italic: true
            font.pixelSize: details.compact ? 13 : 15
        }
        Text {
            anchors.baseline: number.baseline
            text: details.count
            color: "#ddffffff"
            font.pixelSize: details.largeCount ? 12 : details.compact ? 14 : 16
            font.weight: Font.Medium
            font.features: ({
                    "tnum": 1
                })
        }
    }
    Rectangle {
        id: divider
        x: position.width + details.gap
        anchors.verticalCenter: parent.verticalCenter
        height: details.compact ? 30 : 36
        width: 1
        color: "#33ffffff"
    }
    Column {
        id: labels
        anchors.left: divider.right
        anchors.leftMargin: details.gap
        anchors.right: parent.right
        anchors.verticalCenter: parent.verticalCenter
        spacing: 3
        Text {
            objectName: "photoFolder"
            width: parent.width
            text: details.folderName
            textFormat: Text.PlainText
            elide: Text.ElideRight
            color: "#ffd396"
            font.capitalization: Font.AllUppercase
            font.pixelSize: details.compact ? 9 : 10
            font.weight: Font.DemiBold
            font.letterSpacing: details.compact ? .8 : 1.4
        }
        Row {
            id: caption
            objectName: "photoCaption"
            readonly property font face: Qt.font({
                family: Qt.platform.os === "osx" ? "Avenir Next" : "Segoe UI",
                pixelSize: details.compact ? 14 : 17,
                weight: Font.Medium,
                letterSpacing: .15
            })
            Text {
                id: base
                width: Math.min(implicitWidth, Math.max(0, labels.width - extension.width - sequence.width))
                text: details.stem.slice(0, details.stem.length - details.suffix.length)
                font: caption.face
                textFormat: Text.PlainText
                elide: Text.ElideRight
                color: "white"
            }
            Text {
                id: sequence
                objectName: "photoSequence"
                width: Math.min(implicitWidth, Math.max(0, labels.width - extension.width))
                text: details.suffix
                font: caption.face
                elide: Text.ElideLeft
                color: "white"
            }
            Text {
                id: extension
                objectName: "photoExtension"
                anchors.baseline: base.width > 0 ? base.baseline : sequence.baseline
                width: Math.min(implicitWidth, Math.max(0, labels.width * .45))
                text: details.fileName.slice(details.stem.length)
                textFormat: Text.PlainText
                elide: Text.ElideRight
                font.family: caption.face.family
                font.pixelSize: caption.face.pixelSize * .9
                color: "#acffffff"
            }
        }
    }
}
