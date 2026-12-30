pragma ComponentBehavior: Bound

import QtQuick
import "formats.js" as Formats

// The start screen's filmstrip, parted around the tour. It holds the tour's photos only. The photo on show is behind
// the bar and lights it, the earlier ones are left of it and the later ones right.
ViewerOverlay {
    id: strip

    // The start screen's, then one for each lesson.
    required property list<int> photos
    // The strip may show soon, so its pictures load. They stay until it has faded out.
    required property bool offered
    readonly property bool loaded: offered || visible
    readonly property bool ready: {
        if (thumbnails.count < photos.length || lights.count < photos.length)
            return false;
        for (let i = 0; i < photos.length; ++i) {
            if ((thumbnails.itemAt(i) as Image)?.status !== Image.Ready || !(lights.itemAt(i) as PhotoBack)?.ready)
                return false;
        }
        return true;
    }
    // From 1 to lessons, or 0 at the start.
    required property int lesson
    required property int lessons
    // The width there is for the bar, the photos beside it and the arrows.
    required property real room

    // The last lesson plays ShotView's question here: "ask", "waiting" or "done", as in DefaultViewer. Else empty.
    property string step
    // The drawn pointer is on the drawn YES.
    property bool lit: false
    // The middle of the drawn YES.
    readonly property point yes: Qt.point((width + barWidth) / 2 - close.width - 30, height / 2)

    // Comes before lessonRequested.
    signal pressed
    signal lessonRequested(lesson: int)
    signal closed
    // The button that had the keyboard has nowhere to go any more.
    signal focusLeft

    // The strip is a little higher, for the arrows.
    readonly property int barHeight: 32
    readonly property int barWidth: Math.min(384, room - 48)
    readonly property int stride: 56
    // Photos on each side of the bar.
    readonly property int sides: Math.max(0, Math.min(5, Math.floor((room - barWidth - 114) / (2 * stride))))
    readonly property int filmWidth: barWidth + (sides ? 12 + 2 * sides * stride : 0)
    // In a narrow window the arrows move closer.
    readonly property int arrowWidth: Math.min(36, (room - filmWidth) / 2)
    readonly property int arrowGap: Math.min(15, (room - filmWidth) / 2 - arrowWidth)

    width: filmWidth + 2 * (arrowGap + arrowWidth)
    height: 38

    component Edge: Rectangle {
        width: 1
        height: parent.height
        color: "#59ffffff"
    }

    component Line: Text {
        height: parent?.height ?? 0
        horizontalAlignment: Text.AlignHCenter
        verticalAlignment: Text.AlignVCenter
        color: "white"
        font: next.font
    }

    component Fade: NumberAnimation {
        duration: 270
    }

    component Arrow: PhotoButton {
        id: arrow
        required property int direction
        readonly property bool possible: direction > 0 ? strip.lesson < strip.lessons : strip.lesson > 0
        objectName: direction < 0 ? "tourPrevious" : "tourNext"
        width: strip.arrowWidth
        height: strip.height
        glyph: direction > 0 ? "right" : "left"
        glyphSize: 18
        hint: direction > 0 ? qsTr("Next") : qsTr("Previous")
        keyLabel: direction > 0 ? "→" : "←"
        enabled: possible
        // The disabled strip fades out as it was, so only this dims an arrow.
        opacity: possible ? 1 : .34
        onPressed: strip.pressed()
        onClicked: strip.lessonRequested(strip.lesson + direction)
        // A disabled button loses the keyboard, also when a key took the last step.
        onActiveFocusChanged: {
            if (!activeFocus && !possible)
                strip.focusLeft();
        }
        background: Rectangle {
            color: "transparent"
            border.color: "white"
            border.width: arrow.visualFocus ? 1 : 0
        }
    }

    Item {
        id: film
        objectName: "tourFilm"
        // The photo behind the bar.
        property real current: strip.lesson
        Behavior on current {
            enabled: strip.animate && strip.visible
            NumberAnimation {
                duration: 380
                easing.type: Easing.OutQuint
            }
        }
        // A place's center, from the middle of the bar. Place 0 is behind it, 1 is the first on its right, -1 on its left.
        function center(place: real): real {
            const away = Math.abs(place);
            return Math.sign(place) * (Math.min(away, 1) * (strip.barWidth / 2 + 38) + Math.max(0, away - 1) * strip.stride);
        }

        anchors.centerIn: parent
        width: strip.filmWidth
        height: strip.barHeight
        clip: true
        opacity: strip.step === "waiting" ? 0 : 1
        Behavior on opacity {
            enabled: strip.animate
            Fade {}
        }

        Repeater {
            id: thumbnails
            model: strip.photos
            Image {
                required property int modelData
                required property int index
                objectName: "tourPhoto"
                x: film.width / 2 + film.center(index - film.current) - width / 2
                width: 48
                height: film.height
                opacity: .8
                source: strip.loaded ? "scenes/tour/" + modelData + ".jpg" : ""
                fillMode: Image.PreserveAspectCrop
                mipmap: true
                asynchronous: true
            }
        }
    }

    Arrow {
        direction: -1
    }

    Item {
        id: bar
        objectName: "tourFrame"
        anchors.centerIn: parent
        width: strip.barWidth
        height: strip.barHeight
        opacity: strip.step === "waiting" ? 0 : 1
        Behavior on opacity {
            enabled: strip.animate
            Fade {}
        }
        // Words change at once while the bar isn't seen.
        readonly property bool fading: strip.animate && opacity > 0

        Repeater {
            id: lights
            model: strip.photos
            PhotoBack {
                required property int modelData
                required property int index
                objectName: "tourLight"
                anchors.fill: parent
                photo: strip.loaded ? "scenes/tour/" + modelData + ".jpg" : ""
                // The middle of the sky.
                stride: 700
                slot: .21
                slots: 1
                framed: false
                shade: index ? "#66090e16" : "#4010304b"
                opacity: index <= strip.lesson ? 1 : 0
                visible: opacity > 0
                Behavior on opacity {
                    enabled: strip.animate && strip.visible
                    NumberAnimation {
                        duration: 400
                    }
                }
            }
        }

        // Hidden behind the drawn question, the button keeps the keyboard and still works with it.
        Item {
            width: parent.width - close.width
            height: parent.height
            opacity: strip.step ? 0 : 1
            Behavior on opacity {
                enabled: bar.fading
                Fade {}
            }
            Line {
                objectName: "tourStep"
                visible: strip.lesson > 0
                width: parent.width - next.width
                text: qsTr("TOUR %1 OF %2").arg(strip.lesson).arg(strip.lessons)
            }
            OfferButton {
                id: next
                objectName: "tourBar"
                opacity: 1 // As the arrows, not dimmed by the fade. So is ×.
                anchors.right: parent.right
                width: strip.lesson ? 72 : parent.width
                text: !strip.lesson ? qsTr("START THE TOUR") : strip.lesson < strip.lessons ? qsTr("NEXT") : qsTr("DONE")
                font.letterSpacing: 1
                font.weight: Font.DemiBold
                onPressed: strip.pressed()
                onClicked: strip.lessonRequested((strip.lesson + 1) % (strip.lessons + 1))
                Edge {
                    visible: strip.lesson > 0
                }
            }
        }
        OfferButton {
            id: close
            objectName: "tourClose"
            opacity: strip.step === "done" ? 0 : 1
            Behavior on opacity {
                enabled: bar.fading
                Fade {}
            }
            anchors.right: parent.right
            width: 36
            glyph: "close"
            glyphSize: 14
            hint: qsTr("Close")
            onClicked: strip.closed()
            Edge {}
        }

        // The question as DefaultOffer shows it. It only plays, so a screen reader keeps hearing the bar's own words.
        Item {
            width: parent.width - close.width
            height: parent.height
            opacity: strip.step === "ask" || strip.step === "waiting" ? 1 : 0
            visible: opacity > 0
            Behavior on opacity {
                enabled: bar.fading
                Fade {}
            }
            Line {
                objectName: "tourQuestion"
                width: parent.width - 60
                padding: 3
                leftPadding: 8
                rightPadding: 8
                text: Formats.question("JPEG")
                fontSizeMode: Text.Fit
                wrapMode: Text.WordWrap
                minimumPixelSize: 6
                Accessible.ignored: true
            }
            Rectangle {
                anchors.right: parent.right
                width: 60
                height: parent.height
                color: strip.lit ? "#47ffffff" : "transparent"
                Edge {}
            }
            Line {
                objectName: "tourYes"
                anchors.right: parent.right
                width: 60
                text: qsTr("YES")
                Accessible.ignored: true
            }
        }
        Line {
            objectName: "tourDone"
            width: parent.width
            opacity: strip.step === "done" ? 1 : 0
            visible: opacity > 0
            text: "✓  JPEG"
            Accessible.ignored: true
            Behavior on opacity {
                enabled: bar.fading
                Fade {}
            }
        }
        // Clicks don't reach what the drawing hides. Only the question leaves × as it is.
        MouseArea {
            width: parent.width - (strip.step === "ask" ? close.width : 0)
            height: parent.height
            visible: strip.step !== ""
            hoverEnabled: true
            cursorShape: Qt.ArrowCursor
        }
        Rectangle {
            anchors.fill: parent
            color: "transparent"
            border.color: "#73ffffff"
        }
    }

    Arrow {
        direction: 1
        anchors.right: parent.right
    }
}
