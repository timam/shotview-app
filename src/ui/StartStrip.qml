pragma ComponentBehavior: Bound

import QtQuick
import "formats.js" as Formats

// The start screen's filmstrip, parted around the tour. Its photos move one place with each lesson.
ViewerOverlay {
    id: strip

    // Lights the bar.
    required property string photo
    // The strip may show soon, so its pictures load. They stay until it has faded out.
    required property bool offered
    readonly property bool loaded: offered || visible
    readonly property bool ready: {
        for (let i = 0; i < photos.count; ++i) {
            if ((photos.itemAt(i) as Image)?.status !== Image.Ready)
                return false;
        }
        return bar.ready;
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
        // The photos stand in a ring, and this one is first.
        property real first: strip.lesson
        Behavior on first {
            enabled: strip.animate && strip.visible
            NumberAnimation {
                duration: 380
                easing.type: Easing.OutQuint
            }
        }
        // A place's center, from the middle of the bar. Places 0 to 4 are left of it, 5 to 9 right.
        function center(place: real): real {
            const edge = strip.barWidth / 2 + 38;
            if (place <= 4)
                return (place - 4) * strip.stride - edge;
            // From one side to the other, a photo passes behind the bar.
            return place >= 5 ? (place - 5) * strip.stride + edge : (2 * (place - 4) - 1) * edge;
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
            id: photos
            model: [2851, 2845, 2841, 2853, 2844, 2846, 2850, 2848, 2852, 2847, 2842]
            Image {
                required property int modelData
                required property int index
                readonly property real turned: (index - film.first + photos.count) % photos.count
                // The last place is out of sight, on the way from one end to the other.
                readonly property real place: turned > photos.count - 1 ? turned - photos.count : turned
                objectName: "tourPhoto"
                x: film.width / 2 + film.center(place) - width / 2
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

    PhotoBack {
        id: bar
        objectName: "tourFrame"
        anchors.centerIn: parent
        width: strip.barWidth
        height: strip.barHeight
        photo: strip.loaded ? strip.photo : ""
        // The blue middle of the sky.
        stride: 700
        slot: .21
        slots: 1
        framed: false
        shade: "#4010304b"
        opacity: strip.step === "waiting" ? 0 : 1
        Behavior on opacity {
            enabled: strip.animate
            Fade {}
        }
        // Words change at once while the bar isn't seen.
        readonly property bool fading: strip.animate && opacity > 0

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
