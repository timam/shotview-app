pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls.Basic

// A short list of photo formats. It scrolls after eight.
Menu {
    id: formatMenu

    required property var names
    // Formats that already open in ShotView get a tick, and the chosen one a dot.
    property var ticked: []
    property string chosen
    property string prefix: "format"
    readonly property string typeface: Qt.platform.os === "osx" ? "Avenir Next" : "Segoe UI"

    signal picked(format: string)

    width: 120
    height: Math.min(implicitHeight, 8 * 28 + topPadding + bottomPadding)
    verticalPadding: 6
    horizontalPadding: 1
    popupType: Popup.Item
    background: Rectangle {
        color: "#1b1c20"
        border.color: "#33ffffff"
    }

    Instantiator {
        model: formatMenu.names
        delegate: MenuItem {
            id: option
            required property int index
            required property string modelData
            readonly property bool set: formatMenu.ticked.includes(modelData)
            objectName: formatMenu.prefix + index
            implicitHeight: 28
            text: modelData
            Accessible.name: set ? qsTr("%1, opens in ShotView").arg(modelData) : modelData
            onTriggered: formatMenu.picked(modelData)
            background: Rectangle {
                color: option.highlighted ? "#24ffffff" : "transparent"
            }
            contentItem: Text {
                text: option.text
                textFormat: Text.PlainText
                color: "white"
                font.family: formatMenu.typeface
                font.pixelSize: 11
                font.weight: Font.Medium
                font.letterSpacing: 1
                leftPadding: 6
                rightPadding: 18
                elide: Text.ElideMiddle
                verticalAlignment: Text.AlignVCenter
                Rectangle {
                    visible: option.modelData === formatMenu.chosen
                    anchors.right: parent.right
                    anchors.rightMargin: 8
                    anchors.verticalCenter: parent.verticalCenter
                    width: 5
                    height: 5
                    radius: 2.5
                    color: "white"
                }
                Text {
                    visible: option.set
                    anchors.right: parent.right
                    anchors.rightMargin: 6
                    anchors.verticalCenter: parent.verticalCenter
                    text: "✓"
                    color: "white"
                    font: parent.font
                }
            }
        }
        onObjectAdded: (index, item) => formatMenu.insertItem(index, item)
        onObjectRemoved: (index, item) => formatMenu.removeItem(item)
    }
}
