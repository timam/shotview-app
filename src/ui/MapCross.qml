pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls.Basic

// Stands in for a map that didn't load: two lines that cross at the photo's point, its coordinates on them,
// and the words that show the map. The item lies at the point.
Item {
    id: cross

    // hidden, waiting, ready or failed.
    required property string stage
    required property bool animate
    // How far the map's room reaches from the point.
    required property real west
    required property real east
    required property real north
    required property real south
    // "46.6943 N, 12.0854 E"
    required property string coordinates
    required property string region
    required property bool compact
    required property bool below
    // Too low for an upright number: both stand on the level line.
    readonly property bool flat: compact || below || north < 224
    readonly property list<string> numbers: coordinates.split(", ")
    readonly property string latitude: numbers[0]
    readonly property string longitude: numbers[1] ?? ""
    // Smaller only where a long number would leave its room.
    readonly property int size: Math.min(flat ? 20 : 26, 100 * east / metrics.advanceWidth(latitude), 100 * (flat ? west - 1 : north - 14) / metrics.advanceWidth(longitude))
    readonly property bool lit: again.hovered || again.visualFocus

    signal retried
    // The words had the keyboard focus and are gone.
    signal focusLeft

    onStageChanged: {
        const shows = stage === "failed";
        fade.stop();
        // A new photo's numbers are in it already, so it leaves at once.
        if (animate && (shows || (stage === "ready" && opacity > 0))) {
            fade.to = shows ? 1 : 0;
            fade.start();
        } else {
            opacity = shows ? 1 : 0;
        }
        if (!shows && again.activeFocus)
            focusLeft();
    }
    enabled: stage === "failed"
    opacity: 0
    visible: opacity > 0
    NumberAnimation on opacity {
        id: fade
        running: false
        duration: 220
        easing.type: Easing.OutCubic
    }

    FontMetrics {
        id: metrics
        font.family: level.font.family
        font.pixelSize: 100
        font.weight: level.font.weight
        font.letterSpacing: 6
    }

    component Arm: Rectangle {
        width: 1
        height: 1
        color: "white"
        opacity: cross.lit ? .85 : .32
        Behavior on opacity {
            enabled: cross.animate
            NumberAnimation {
                duration: 180
            }
        }
    }
    component Number: PhotoText {
        // Windows has no thinner one than Light and takes that.
        font.weight: Font.ExtraLight
        font.pixelSize: cross.size
        font.letterSpacing: cross.size * .06
        activeFocusOnTab: false
    }

    Arm {
        x: -13 - width
        width: cross.west
    }
    Arm {
        x: 14
        width: cross.east
    }
    Arm {
        y: -cross.north
        height: cross.north - 13
    }
    Arm {
        y: 14
        height: cross.south - 14
    }

    Number {
        id: level
        objectName: "mapLatitude"
        x: 14
        base: -11
        label: [qsTr("Place"), cross.region].join(" ").trim()
        Accessible.name: label + " " + cross.coordinates
        parts: [
            {
                text: cross.latitude
            }
        ]
    }
    Item {
        x: cross.flat ? -14 - upright.implicitWidth + upright.font.letterSpacing : -11
        y: cross.flat ? 0 : -14
        rotation: cross.flat ? 0 : -90
        Number {
            id: upright
            objectName: "mapLongitude"
            base: cross.flat ? -11 : 0
            Accessible.ignored: true
            parts: [
                {
                    text: cross.longitude
                }
            ]
        }
    }
    PhotoText {
        id: land
        objectName: "mapRegion"
        caption: true
        x: -13 - cross.west
        width: cross.west
        base: cross.flat ? 24 : 29
        spacing: cross.flat ? 15 : 18
        horizontalAlignment: TextEdit.AlignRight
        wrapMode: TextEdit.Wrap
        parts: [
            {
                text: cross.flat || captions.advanceWidth(cross.region.toUpperCase()) > cross.west ? cross.region.toUpperCase().replace(", ", ",\n") : cross.region.toUpperCase()
            }
        ]
    }
    FontMetrics {
        id: captions
        font: land.font
    }

    AbstractButton {
        id: again
        objectName: "mapAgain"
        x: -15
        y: -15
        width: Math.min(222, cross.east + 29)
        height: cross.flat ? 55 : 63
        focusPolicy: Qt.TabFocus
        text: qsTr("SHOW THE MAP")
        Accessible.name: qsTr("Show the map")
        onClicked: cross.retried()
        Keys.onReturnPressed: event => {
            if (!event.isAutoRepeat)
                click();
        }
        Keys.onEnterPressed: event => {
            if (!event.isAutoRepeat)
                click();
        }
        HoverHandler {
            cursorShape: Qt.PointingHandCursor
        }
        contentItem: Item {
            Rectangle {
                x: 3
                y: 3
                width: 24
                height: 24
                radius: 12
                color: "transparent"
                border.color: "white"
                opacity: cross.lit ? 1 : 0
                scale: cross.lit ? 1 : .6
                Behavior on opacity {
                    enabled: cross.animate
                    NumberAnimation {
                        duration: 180
                    }
                }
                Behavior on scale {
                    enabled: cross.animate
                    NumberAnimation {
                        duration: 180
                    }
                }
            }
            Words {
                id: title
                objectName: "mapWords"
                base: cross.flat ? 27 : 33
                text: again.text
                font.pixelSize: cross.below ? 16 : cross.flat ? 18 : 20
                font.letterSpacing: 1
                color: "white"
            }
            Rectangle {
                x: title.x
                y: 15 + (cross.flat ? 32 : 40)
                width: title.width
                height: 1
                visible: !again.visualFocus
                color: cross.lit ? "white" : "#80ffffff"
                Behavior on color {
                    enabled: cross.animate
                    ColorAnimation {
                        duration: 180
                    }
                }
            }
            Rectangle {
                anchors.fill: title
                anchors.margins: -7
                visible: again.visualFocus
                color: "transparent"
                border.color: "white"
            }
        }
    }

    component Words: Text {
        // Where the letters stand below the level line.
        required property real base
        x: 29
        y: 15 + base - baselineOffset
        color: "#e0ffffff"
        font.family: level.face
        font.pixelSize: 10
        font.weight: Font.DemiBold
        font.letterSpacing: 1.5
    }
}
