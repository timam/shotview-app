import QtQuick
import QtQuick.Controls.Basic

Item {
    id: empty

    required property bool compact
    required property bool animate
    signal openRequested

    implicitWidth: 296
    implicitHeight: content.implicitHeight

    // Clicks beside the button must not count as backdrop clicks, which close the viewer.
    MouseArea {
        anchors.fill: parent
    }

    Column {
        id: content
        spacing: 42

        Image {
            visible: !empty.compact
            width: 296
            height: 450
            source: "icons/badge-gray.svg"
            sourceSize: Qt.size(width, height)
        }

        Button {
            id: open
            objectName: "openPhoto"
            width: 296
            height: 182
            focusPolicy: Qt.TabFocus
            text: qsTr("Open photo")
            onClicked: empty.openRequested()

            background: Item {
                Image {
                    y: open.down ? 4 : open.hovered || open.visualFocus ? -8 : 0
                    source: "icons/photo-cards.svg"
                    sourceSize: Qt.size(296, 140)
                    Behavior on y {
                        enabled: empty.animate
                        NumberAnimation {
                            duration: 160
                            easing.type: Easing.OutCubic
                        }
                    }
                }
                Image {
                    y: 78
                    source: "icons/photo-pocket.svg"
                    sourceSize: Qt.size(296, 104)
                }
                Rectangle {
                    visible: open.visualFocus
                    anchors.fill: parent
                    anchors.margins: -8
                    radius: 28
                    color: "transparent"
                    border.color: "#91bdff"
                    border.width: 2
                }
            }
            contentItem: Text {
                topPadding: 106
                horizontalAlignment: Text.AlignHCenter
                verticalAlignment: Text.AlignVCenter
                text: open.text
                color: "#17161b"
                font.family: Qt.platform.os === "osx" ? "Avenir Next" : "Segoe UI"
                font.pixelSize: 26
                font.weight: Font.DemiBold
            }
            HoverHandler {
                cursorShape: Qt.PointingHandCursor
            }
        }
    }
}
