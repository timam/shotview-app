pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Shapes

// Names both files of a stack under the open thumbnail. The one in front is bright, and an arrow stands
// beside the other, for the key that brings it to the front. The words never move.
Item {
    id: words

    // JPEG or HEIC. Empty without a pair.
    required property string pair
    required property bool rawFront
    // False while the arrow keys do something else.
    required property bool keys
    // True while the chosen file isn't on screen yet.
    required property bool waiting
    required property bool animate
    readonly property int reach: 12

    signal chosen

    visible: pair !== "" && opacity > 0
    enabled: opacity === 1
    implicitWidth: row.width
    implicitHeight: 18

    Row {
        id: row
        anchors.verticalCenter: parent.verticalCenter
        Word {
            objectName: "pairRaw"
            text: "RAW"
            front: words.rawFront
            direction: -1
        }
        Word {
            objectName: "pairOther"
            text: words.pair === "JPEG" ? "JPG" : words.pair
            front: !words.rawFront
            direction: 1
        }
    }

    component Word: AbstractButton {
        id: word
        required property bool front
        // Where its file lies: -1 above, 1 below.
        required property int direction
        implicitWidth: label.implicitWidth + 12
        implicitHeight: 18
        focusPolicy: Qt.NoFocus
        checked: front
        Accessible.role: Accessible.RadioButton
        Accessible.name: text
        onClicked: {
            if (!front)
                words.chosen();
        }
        HoverHandler {
            enabled: !word.front
            cursorShape: Qt.PointingHandCursor
        }
        contentItem: Item {
            Text {
                id: label
                anchors.centerIn: parent
                // The last letter's spacing stands outside.
                anchors.horizontalCenterOffset: .5
                text: word.text
                color: "white"
                opacity: word.front ? 1 : word.hovered ? .8 : .45
                font.family: Qt.platform.os === "osx" ? "Avenir Next" : "Segoe UI"
                font.pixelSize: 9
                font.weight: Font.DemiBold
                font.letterSpacing: 1.1
                SequentialAnimation on opacity {
                    running: word.front && words.waiting && words.animate
                    loops: Animation.Infinite
                    onStopped: label.opacity = Qt.binding(() => word.front ? 1 : word.hovered ? .8 : .45)
                    NumberAnimation {
                        to: .6
                        duration: 600
                        easing.type: Easing.InOutSine
                    }
                    NumberAnimation {
                        to: 1
                        duration: 600
                        easing.type: Easing.InOutSine
                    }
                }
            }
            // The same shape as the arrows at the ends of the filmstrip.
            Shape {
                objectName: "arrow"
                visible: words.keys && !word.front
                x: word.direction < 0 ? label.x - 5 - width : label.x + label.width + 4
                anchors.verticalCenter: parent.verticalCenter
                width: 7
                height: 5
                rotation: word.direction < 0 ? 0 : 180
                preferredRendererType: Shape.CurveRenderer
                ShapePath {
                    strokeColor: "white"
                    strokeWidth: 1.2
                    fillColor: "transparent"
                    capStyle: ShapePath.RoundCap
                    joinStyle: ShapePath.RoundJoin
                    PathSvg {
                        path: "M.6 4.2L3.5 1L6.4 4.2"
                    }
                }
            }
        }
    }
}
