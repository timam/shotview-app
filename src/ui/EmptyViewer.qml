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
    // Finds the room beside Finder's windows. Null where ShotView doesn't lead to Finder.
    property var guide: null
    readonly property bool guiding: guide?.guiding ?? false
    readonly property rect room: guide?.area ?? Qt.rect(0, 0, 0, 0)
    // From 0 in the landscape's place to 1 over the whole window.
    property real grown: guiding ? 1 : 0
    Behavior on grown {
        enabled: empty.animate
        NumberAnimation {
            duration: 500
            easing.type: Easing.OutQuint
        }
    }
    readonly property string photo: "scenes/open.jpg"
    // For the frames of Preferences.
    readonly property var photos: ["jpeg", "heic", "png", "tiff", "webp"].map(name => "scenes/" + name + ".jpg")
    // The landscape's place while it isn't grown.
    readonly property rect area: {
        const width = place.source.width * place.fitScale;
        return Qt.rect(Math.round((empty.width - width) / 2), Math.round((empty.height - width / 1.5) / 2), width, width / 1.5);
    }
    readonly property string typeface: Qt.platform.os === "osx" ? "Avenir Next" : "Segoe UI"

    signal openRequested

    component Words: Text {
        color: "white"
        style: Text.Raised
        styleColor: "#99090a10"
        font.family: empty.typeface
        font.letterSpacing: 3
    }

    component StartLine: Words {
        font.pixelSize: Math.max(11, 15 * landscape.width / 1080)
        font.weight: Font.DemiBold
    }

    Viewport {
        id: place
        surface: Qt.size(empty.width, empty.height)
        source: Qt.size(30000, 20000)
        nativeMenuInset: empty.menuInset
    }

    Button {
        id: landscape
        objectName: "openPhoto"
        width: empty.area.width + (empty.width - empty.area.width) * empty.grown
        height: empty.area.height + (empty.height - empty.area.height) * empty.grown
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
                    wordless: empty.wordless || empty.guiding
                    dropping: empty.dropping
                    sink: !scene.ready ? 120 : landscape.hovered ? -10 : 0
                }
            }
            // Behind the words beside Finder, the sunset and the clouds are darker.
            Rectangle {
                anchors.fill: parent
                opacity: empty.grown
                gradient: Gradient {
                    GradientStop {
                        position: 0
                        color: "#57181a3a"
                    }
                    GradientStop {
                        position: .45
                        color: "#80181a3a"
                    }
                    GradientStop {
                        position: .62
                        color: "#8f181a3a"
                    }
                    GradientStop {
                        position: 1
                        color: "#5c181a3a"
                    }
                }
            }
            StartLine {
                objectName: "dropLine"
                y: parent.height * .611
                anchors.horizontalCenter: parent.horizontalCenter
                visible: !empty.guide && !empty.dropping && !empty.wordless
                text: qsTr("OR DROP ONE")
            }
            // Only says where photos are. A click on it is a click on the landscape.
            Row {
                objectName: "finderLine"
                y: parent.height * .636 - height / 2
                anchors.horizontalCenter: parent.horizontalCenter
                visible: !!empty.guide && !empty.guiding && !empty.dropping && !empty.wordless
                spacing: finderText.font.pixelSize * .85
                Image {
                    width: finderText.font.pixelSize * 1.9
                    height: width
                    source: empty.guide ? "image://apps/color/com.apple.finder" : ""
                    sourceSize: Qt.size(128, 128)
                    mipmap: true
                    Accessible.ignored: true
                }
                StartLine {
                    id: finderText
                    anchors.verticalCenter: parent.verticalCenter
                    text: qsTr("OR DRAG ONE FROM FINDER")
                }
            }
            Rectangle {
                visible: landscape.visualFocus && !empty.guiding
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

    // While Finder is in front, a click on ShotView only comes back to it.
    MouseArea {
        objectName: "finderCatcher"
        anchors.fill: parent
        visible: empty.guiding
        acceptedButtons: Qt.AllButtons
        cursorShape: Qt.ArrowCursor
    }

    Item {
        id: words
        x: empty.room.x
        y: empty.room.y
        width: empty.room.width
        height: empty.room.height
        visible: empty.guiding && width > 0
        opacity: visible ? 1 : 0
        Behavior on opacity {
            enabled: empty.animate
            NumberAnimation {
                duration: 400
            }
        }

        Words {
            id: large
            objectName: "finderWords"
            // The letter size at which two rows fill the height.
            readonly property real pair: Math.min(110, height / 2.3)
            // Down to just below the last row of capitals.
            readonly property real rows: (.93 * (lineCount - 1) + 1.1) * fontInfo.pixelSize
            anchors.horizontalCenter: parent.horizontalCenter
            // Capitals leave more room above them than below.
            y: Math.max(0, (height - rows) / 2 - .12 * fontInfo.pixelSize)
            // Two rows stand two words each, never HERE alone.
            width: !empty.dropping && parent.width < 13.4 * pair ? Math.min(parent.width, 8 * pair) : parent.width
            height: parent.height - (other.visible ? other.height + 8 : 0)
            horizontalAlignment: Text.AlignHCenter
            text: empty.dropping ? qsTr("DROP TO OPEN") : qsTr("DRAG YOUR PHOTO HERE")
            wrapMode: Text.WordWrap
            fontSizeMode: Text.Fit
            minimumPixelSize: 24
            font.pixelSize: 110
            font.weight: Font.Bold
            lineHeight: .68
        }
        Words {
            id: other
            objectName: "finderOther"
            readonly property string line: qsTr("OR RIGHT-CLICK › OPEN WITH › SHOTVIEW")
            y: large.y + large.rows + 8
            width: parent.width
            visible: !empty.dropping
            horizontalAlignment: Text.AlignHCenter
            // Too long for one row, it breaks after the first step, never before SHOTVIEW alone.
            text: metrics.advanceWidth(line) > width ? line.replace(" › ", " ›\n") : line
            wrapMode: Text.WordWrap
            font.pixelSize: empty.room.width < 500 ? 13 : 19
            font.weight: Font.Bold
            FontMetrics {
                id: metrics
                font: other.font
            }
        }
    }

    Rectangle {
        objectName: "dropFrame"
        anchors.fill: parent
        visible: empty.guiding && empty.dropping
        color: "transparent"
        border.color: "white"
        border.width: 2
    }
}
