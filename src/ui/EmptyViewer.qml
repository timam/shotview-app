pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls.Basic
import ShotView
import "rects.js" as Rects

// ShotView opened without a photo. The landscape opens one. Its lessons also open over a photo.
Item {
    id: empty

    required property var session
    required property bool animate
    // The macOS menu bar's height, or negative without one.
    required property int menuInset
    // The middle of the filmstrip's row under a photo.
    required property real row
    // Leaves only the landscape, behind Preferences.
    required property bool wordless
    // A panel or a question is open over it.
    required property bool covered
    property bool dropping: false
    // Finds the room beside Finder's windows. Null where ShotView doesn't lead to Finder and has no tour.
    property var guide: null
    readonly property bool guiding: guide?.guiding ?? false
    readonly property rect free: guide?.area ?? Qt.rect(0, 0, 0, 0)
    // The window without the Dock and the menu bar.
    readonly property rect room: guide?.room ?? Qt.rect(0, 0, width, height)
    // The filmstrip stands where a photo's own does. Without a lesson there is none: the Dock has that place.
    readonly property real stripTop: row - strip.barHeight / 2
    // From 0 on the start screen to 1 behind Preferences.
    property real aside: wordless ? 1 : 0
    Behavior on aside {
        enabled: empty.animate
        Glide {}
    }
    // From 0 in the landscape's place to 1 over the whole window.
    property real grown: guiding ? 1 : 0
    Behavior on grown {
        enabled: empty.animate
        Glide {}
    }
    readonly property list<string> scenes: lessons.map((lesson, i) => i ? "scenes/tour/large-" + lesson.photo + ".jpg" : "scenes/open.jpg")
    readonly property string photo: scenes[lesson]
    // For the frames of Preferences.
    readonly property var photos: ["jpeg", "heic", "png", "tiff", "webp", "tour/2847"].map(name => "scenes/" + name + ".jpg")
    // The landscape's place, where a photo of its shape would stand. A tall Dock covers its lower edge.
    readonly property rect area: {
        const width = place.source.width * place.fitScale;
        return Qt.rect(Math.round((empty.width - width) / 2), Math.round((empty.height - width / 1.5) / 2), width, width / 1.5);
    }
    readonly property string typeface: Qt.platform.os === "osx" ? "Avenir Next" : "Segoe UI"

    // The tour's lesson on show, or 0 on the start screen.
    property int lesson: 0
    readonly property list<var> lessons: [
        {
            photo: 2849,
            words: [qsTr("OPEN A"), qsTr("PHOTO")],
            sizes: [120, 175]
        },
        {
            photo: 2841,
            words: [qsTr("DRAG"), qsTr("ONE IN")],
            sizes: [102, 170]
        },
        {
            photo: 2853,
            words: [qsTr("OR"), qsTr("RIGHT-CLICK")],
            sizes: [102, 119]
        },
        {
            photo: 2844,
            words: [qsTr("FROM"), qsTr("THE MENU")],
            sizes: [102, 146]
        },
        {
            photo: 2842,
            words: [qsTr("USE THE"), qsTr("ARROWS")],
            sizes: [102, 158]
        },
        {
            photo: 2846,
            words: [qsTr("DOUBLE-CLICK"), qsTr("TO ZOOM")],
            sizes: [95, 150]
        },
        {
            photo: 2847,
            words: [qsTr("MAKE IT"), qsTr("DEFAULT")],
            sizes: [102, 158]
        }
    ]

    signal openRequested
    // The button that had the keyboard is gone.
    signal focusLeft

    function startTour() {
        if (!visible || !guide)
            return;
        go(1);
        // The second click of a double-click lands on the landscape.
        doubleClick.restart();
    }

    // Only while it is seen, or the Dock would stay hidden after it.
    function go(to: int) {
        if (visible && guide)
            lesson = Math.max(0, Math.min(lessons.length - 1, to));
    }

    function endTour() {
        lesson = 0;
    }

    // A click on the landscape, beside it, on DONE or on × ends the tour. The second one of a double-click does nothing.
    property bool repeated: false
    function pressed() {
        repeated = doubleClick.running;
    }
    // False when the click may do what it does on the start screen.
    function leaveByClick(): bool {
        if (repeated) {
            repeated = false;
            return true;
        }
        if (!lesson)
            return false;
        endTour();
        doubleClick.restart();
        return true;
    }
    Timer {
        id: doubleClick
        interval: Application.styleHints.mouseDoubleClickInterval
    }

    onLessonChanged: {
        session.touring = lesson > 0;
        // The strip leaves with the tour, and fades out as it was.
        if (!lesson) {
            if (!landscape.activeFocus)
                focusLeft();
            return;
        }
        strip.lesson = lesson;
        strip.step = "";
        strip.lit = false;
    }
    onGuidingChanged: {
        if (guiding)
            endTour();
    }
    onVisibleChanged: {
        if (!visible) {
            endTour();
            focusLeft();
        }
    }
    Connections {
        target: empty.session
        function onTouringChanged() {
            if (empty.session.touring)
                return;
            empty.endTour();
            // The Dock may have changed while the tour hid it.
            empty.guide?.readReserved();
        }
    }

    component Glide: NumberAnimation {
        duration: 500
        easing.type: Easing.OutQuint
    }

    component Words: Text {
        color: "white"
        style: Text.Raised
        styleColor: "#99090a10"
        font.family: empty.typeface
        font.letterSpacing: 3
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
        readonly property rect spot: Rects.between(empty.area, Qt.rect(0, 0, empty.width, empty.height), empty.grown)
        x: spot.x
        y: spot.y
        width: spot.width
        height: spot.height
        padding: 0
        horizontalPadding: 0 // Basic adds 2, which left a strip at each side.
        focusPolicy: Qt.TabFocus
        hoverEnabled: true
        clip: true
        text: empty.lesson ? qsTr("Close the lessons") : qsTr("Open a photo")
        onPressed: empty.pressed()
        onClicked: {
            if (!empty.leaveByClick())
                empty.openRequested();
        }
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
                    photos: empty.scenes
                    lesson: empty.lesson
                    ahead: !!empty.guide
                    words: empty.lessons[empty.lesson].words
                    sizes: empty.lessons[empty.lesson].sizes
                    high: empty.lesson > 0
                    typeface: empty.typeface
                    animate: empty.animate
                    wordless: empty.wordless || empty.guiding
                    dropping: empty.dropping
                    sink: !scene.ready ? 190 : landscape.hovered && !empty.lesson ? -10 : 0
                }
            }
            // Darker behind the words beside Finder.
            Rectangle {
                anchors.fill: parent
                opacity: empty.grown
                gradient: Gradient {
                    GradientStop {
                        position: 0
                        color: "#570e1c34"
                    }
                    GradientStop {
                        position: .45
                        color: "#800e1c34"
                    }
                    GradientStop {
                        position: .62
                        color: "#8f0e1c34"
                    }
                    GradientStop {
                        position: 1
                        color: "#5c0e1c34"
                    }
                }
            }
            Words {
                objectName: "dropLine"
                y: parent.height * .88
                anchors.horizontalCenter: parent.horizontalCenter
                visible: !empty.guide && !empty.dropping && !empty.wordless
                text: qsTr("OR DROP ONE")
                font.pixelSize: Math.max(11, 15 * landscape.width / 1080)
                font.weight: Font.DemiBold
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

    // Until a first photo was open. Looks as the tour's bar, which it starts. Clear of a tall Dock.
    OfferButton {
        id: show
        objectName: "showMeHow"
        readonly property bool shown: !!empty.guide && !empty.session.photoOpened && scene.ready && !empty.lesson && !empty.guiding && !empty.wordless && !empty.dropping
        anchors.horizontalCenter: landscape.horizontalCenter
        y: Math.round(Math.min(empty.area.y + empty.area.height * .88 - height / 2, empty.room.bottom - 12 - height))
        width: 248
        height: 42
        enabled: shown
        opacity: shown ? 1 : 0
        visible: opacity > 0
        text: qsTr("SEE HOW")
        font.pixelSize: 14
        font.letterSpacing: 1.5
        font.weight: Font.DemiBold
        Behavior on opacity {
            enabled: empty.animate
            NumberAnimation {
                duration: 250
            }
        }
        onPressed: empty.pressed()
        onClicked: {
            // The second click of a double-click that ended the tour.
            if (empty.leaveByClick())
                return;
            empty.startTour();
            empty.focusLeft();
        }
        background: PhotoBack {
            photo: empty.visible && empty.guide ? "scenes/tour/" + empty.lessons[0].photo + ".jpg" : ""
            // The middle of the sky.
            stride: 700
            slot: .21
            slots: 1
            framed: false
            shade: "#4010304b"
            Rectangle {
                anchors.fill: parent
                color: show.down ? "#33ffffff" : show.hovered || show.visualFocus ? "#24ffffff" : "transparent"
                border.color: show.visualFocus ? "white" : "#73ffffff"
            }
        }
    }

    StartStrip {
        id: strip
        x: Math.round((empty.width - width) / 2)
        y: empty.row - height / 2
        offered: empty.visible && !!empty.guide
        shown: offered && empty.lesson > 0 && scene.ready && !empty.guiding && !empty.wordless && ready
        animate: empty.animate
        photos: empty.lessons.map(lesson => lesson.photo)
        lesson: 1
        lessons: empty.lessons.length - 1
        room: empty.width
        Accessible.role: Accessible.Grouping
        Accessible.name: empty.lessons[empty.lesson].words.join(" ")
        onPressed: empty.pressed()
        onLessonRequested: lesson => {
            if (lesson)
                empty.go(lesson);
            else
                empty.leaveByClick();
            // The second click of a double-click on NEXT lands on DONE.
            if (lesson === strip.lessons)
                doubleClick.restart();
        }
        onFocusLeft: empty.focusLeft()
        onClosed: {
            empty.endTour();
            doubleClick.restart();
        }
    }

    // Only a picture: clicks reach what is behind it.
    readonly property bool unseen: !Window.active || !picture.visible || covered
    component Open: LessonOpen {
        animate: empty.animate
        paused: empty.unseen
        stand: empty.area
        room: empty.room
    }
    Loader {
        id: picture
        anchors.fill: parent
        opacity: 1 - empty.aside
        visible: opacity > 0 && !empty.dropping
        sourceComponent: [null, dragLesson, rightLesson, menuLesson, browseLesson, zoomLesson, defaultLesson][empty.lesson] ?? null
        Component {
            id: dragLesson
            Open {
                way: "drag"
            }
        }
        Component {
            id: rightLesson
            Open {
                way: "right"
            }
        }
        Component {
            id: menuLesson
            Open {
                way: "menu"
            }
        }
        Component {
            id: browseLesson
            LessonBrowse {
                animate: empty.animate
                paused: empty.unseen
                stand: empty.area
                room: empty.room
            }
        }
        Component {
            id: zoomLesson
            LessonZoom {
                animate: empty.animate
                paused: empty.unseen
                stand: empty.area
                room: empty.room
            }
        }
        Component {
            id: defaultLesson
            LessonDefault {
                animate: empty.animate
                paused: empty.unseen
                stand: empty.area
                room: empty.room
                yes: Qt.point(strip.x + strip.yes.x, strip.y + strip.yes.y)
                // Not while it is on its way out.
                readonly property bool current: empty.lesson === empty.lessons.length - 1
                onStepChanged: {
                    if (current)
                        strip.step = step;
                }
                onLitChanged: {
                    if (current)
                        strip.lit = lit;
                }
            }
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
        x: empty.free.x
        y: empty.free.y
        width: empty.free.width
        height: empty.free.height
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
            font.pixelSize: empty.free.width < 500 ? 13 : 19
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
