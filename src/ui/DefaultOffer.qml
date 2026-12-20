import QtQuick

Rectangle {
    id: offer

    required property url thumbnail
    required property bool compact
    signal answered(accepted: bool)

    implicitWidth: 416
    implicitHeight: body.y + body.height + 26
    radius: 18
    color: "#1b1309"
    border.color: "#29ffffff"
    Accessible.role: Accessible.Grouping
    Accessible.name: title.text

    MouseArea {
        anchors.fill: parent
        onWheel: wheel => wheel.accepted = true
    }

    Image {
        id: art
        visible: !offer.compact
        width: parent.width
        height: 210
        source: "icons/default-art.svg"
        sourceSize: Qt.size(416, 210)

        Rectangle {
            x: 118
            y: 40
            width: 192
            height: 128
            rotation: -5
            antialiasing: true
            color: "white"
            Image {
                anchors.fill: parent
                anchors.margins: 5
                antialiasing: true
                asynchronous: true
                clip: true
                fillMode: Image.PreserveAspectCrop
                source: offer.visible ? offer.thumbnail : ""
            }
        }
        Image {
            x: 262
            y: 118
            source: "icons/pointer.svg"
            sourceSize: Qt.size(40, 54)
        }
    }

    Column {
        id: body
        x: 26
        y: offer.compact ? 24 : art.height + 24
        width: parent.width - 52

        Text {
            id: title
            width: parent.width
            wrapMode: Text.WordWrap
            text: qsTr("Set ShotView as your default photo viewer?")
            color: "#fafafa"
            font.family: Qt.platform.os === "osx" ? "Avenir Next" : "Segoe UI"
            font.pixelSize: 25
            font.weight: Font.DemiBold
        }
        Text {
            width: parent.width
            topPadding: 10
            bottomPadding: 22
            wrapMode: Text.WordWrap
            text: qsTr("Photos you double-click will open here.")
            color: "#d9cdb8"
            font.pixelSize: 15
        }
        Row {
            spacing: 10
            PhotoButton {
                objectName: "declineDefault"
                width: 147
                height: 44
                outlined: true
                text: qsTr("Not Now")
                onClicked: offer.answered(false)
            }
            PhotoButton {
                id: accept
                objectName: "acceptDefault"
                width: 207
                height: 44
                text: qsTr("Set as Default")
                font.weight: Font.DemiBold
                onClicked: offer.answered(true)
                background: Rectangle {
                    radius: 9
                    color: accept.down ? "#eaa049" : accept.hovered ? "#ffcf8e" : "#ffb65c"
                    border.color: "#91bdff"
                    border.width: accept.visualFocus ? 2 : 0
                }
                contentItem: Text {
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                    text: accept.text
                    color: "#15100a"
                    font: accept.font
                }
            }
        }
    }
}
