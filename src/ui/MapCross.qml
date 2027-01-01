pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls.Basic

// Stands in for a map that didn't load: two lines that cross at the photo's point, its coordinates on them,
// and the words that try again. The item lies at the point.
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
    readonly property real size: {
        const most = below ? 25 : flat ? 36 : 42;
        if (!flat)
            return Math.min(most, (east - 1) / (latitude.length * .56), 212 / (longitude.length * .56));
        return Math.min(most, west / natural(longitude, 1), east / natural(latitude, 1));
    }
    readonly property bool lit: again.hovered || again.visualFocus

    signal retried
    // The words had the keyboard focus and are gone.
    signal focusLeft

    function natural(text: string, size: real): real {
        return metrics.advanceWidth(text) * size / metrics.font.pixelSize;
    }
    // What goes between the letters to make a number this long.
    function spread(text: string, length: real): real {
        return (length - natural(text, size)) / Math.max(1, text.length - 1);
    }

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
        font.family: level.thinFace
        font.pixelSize: 100
        font.weight: Font.Light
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
        font.family: thinFace
        font.weight: Font.Light
        font.pixelSize: cross.size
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
        base: cross.flat ? -11 : -13
        font.letterSpacing: cross.flat ? upright.font.letterSpacing : cross.spread(words, cross.east + 1)
        label: [qsTr("Place"), cross.region].join(" ").trim()
        Accessible.name: label + " " + cross.coordinates
        parts: [
            {
                text: cross.latitude
            }
        ]
    }
    Item {
        x: cross.flat ? -13 - upright.implicitWidth + upright.font.letterSpacing : -13
        y: cross.flat ? 0 : -12
        rotation: cross.flat ? 0 : -90
        Number {
            id: upright
            objectName: "mapLongitude"
            base: cross.flat ? -11 : 0
            // Short numbers stay together.
            font.letterSpacing: cross.flat ? Math.min(cross.size * .08, cross.spread(words, cross.west)) : cross.spread(words, Math.min(213, (cross.east + 1) / cross.latitude.length * words.length))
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
        height: cross.flat ? 96 : 134
        focusPolicy: Qt.TabFocus
        text: qsTr("SHOW THE MAP")
        Accessible.name: qsTr("Show the map. It didn’t load. Try again.")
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
            Words {
                base: cross.flat ? 53 : 70
                text: qsTr("IT DIDN’T LOAD")
            }
            Words {
                base: cross.flat ? 68 : 88
                text: qsTr("TRY AGAIN")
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
