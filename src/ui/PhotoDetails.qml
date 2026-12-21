pragma ComponentBehavior: Bound

import QtQuick

Item {
    id: details

    required property int current
    required property int count
    required property bool compact
    required property color accent

    readonly property bool largeCount: count >= 10000

    implicitWidth: position.width
    implicitHeight: 40
    Accessible.role: Accessible.Grouping
    Accessible.name: qsTr("%1 of %2").arg(current).arg(count)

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
}
