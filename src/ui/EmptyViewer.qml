pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls.Basic
import ShotView

// ShotView opened without a photo. The landscape opens one, and stands where the photo will.
Item {
    id: empty

    required property bool animate
    // The macOS menu bar's height, or negative without one.
    required property int menuInset
    // Leaves only the landscape, behind Preferences.
    required property bool wordless
    property bool dropping: false
    readonly property string photo: "scenes/open.jpg"
    // For the frames of Preferences.
    readonly property var photos: ["jpeg", "heic", "png", "tiff", "webp"].map(name => "scenes/" + name + ".jpg")
    readonly property rect area: Qt.rect(landscape.x, landscape.y, landscape.width, landscape.height)
    readonly property string typeface: Qt.platform.os === "osx" ? "Avenir Next" : "Segoe UI"

    signal openRequested

    Viewport {
        id: place
        surface: Qt.size(empty.width, empty.height)
        source: Qt.size(30000, 20000)
        nativeMenuInset: empty.menuInset
    }

    Button {
        id: landscape
        objectName: "openPhoto"
        width: place.source.width * place.fitScale
        height: width / 1.5
        anchors.centerIn: parent
        padding: 0
        focusPolicy: Qt.TabFocus
        hoverEnabled: true
        clip: true
        text: qsTr("Open a photo")
        onClicked: empty.openRequested()
        background: Item {}
        contentItem: Item {
            Loader {
                id: scene
                readonly property bool ready: (item as Landscape)?.ready ?? false
                anchors.fill: parent
                active: empty.visible
                opacity: ready ? 1 : 0
                Behavior on opacity {
                    enabled: empty.animate
                    NumberAnimation {
                        duration: 350
                    }
                }
                sourceComponent: Landscape {
                    photo: empty.photo
                    typeface: empty.typeface
                    animate: empty.animate
                    wordless: empty.wordless
                    dropping: empty.dropping
                    sink: !scene.ready ? 120 : landscape.hovered ? -10 : 0
                }
            }
            Text {
                y: parent.height * .611
                anchors.horizontalCenter: parent.horizontalCenter
                visible: !empty.dropping && !empty.wordless
                text: qsTr("OR DROP ONE")
                color: "white"
                style: Text.Raised
                styleColor: "#99090a10"
                font.family: empty.typeface
                font.pixelSize: Math.max(11, 15 * landscape.width / 1080)
                font.weight: Font.DemiBold
                font.letterSpacing: 3
            }
            Rectangle {
                visible: landscape.visualFocus
                anchors.fill: parent
                color: "transparent"
                border.color: "white"
                border.width: 2
            }
        }
        HoverHandler {
            cursorShape: Qt.PointingHandCursor
        }
    }
}
