pragma ComponentBehavior: Bound

import QtQuick
import "rects.js" as Rects

// Three ways to open a photo: from Finder with a drag or a right-click, or from ShotView's File menu.
Lesson {
    id: lesson

    // drag, right or menu
    required property string way
    readonly property bool drag: way === "drag"
    readonly property bool menu: way === "menu"

    still: drag ? .47 : menu ? .28 : .52
    Accessible.role: Accessible.StaticText
    Accessible.name: drag ? qsTr("Drag a photo from Finder onto ShotView.") : menu ? qsTr("In the menu bar, choose File, then Open Photo…, and pick a photo.") : qsTr("Right-click a photo in Finder, then choose Open With and ShotView.")

    readonly property real size: fit(.7, 276)
    function readable(pixels: real): real {
        return Math.max(pixels, Math.min(14, 9 / size));
    }
    // The first photo in that window, and where the drag lets it go.
    readonly property rect thumb: Qt.rect(finder.x + 140 * size, finder.y + 46 * size, 104 * size, 70 * size)
    readonly property point drop: Qt.point(stand.x + 230 * unit, stand.y + 488 * unit)
    readonly property point onPhoto: Qt.point(thumb.x + thumb.width / 2, thumb.y + thumb.height / 2)

    function inside(x: real, y: real): point {
        return Qt.point(stand.x + x * unit, stand.y + y * unit);
    }

    // The pointer's stops.
    readonly property var path: {
        if (drag) {
            const icon = Qt.point(dock.place.x + finderIcon.x + finderIcon.width / 2, dock.place.y + finderIcon.y + finderIcon.height / 2);
            return [[0, inside(550, 608)], [.13, icon], [.18, icon], [.33, onPhoto], [.37, onPhoto, true], [.57, drop]];
        }
        if (menu) {
            const title = Qt.point(file.x + file.width / 2, menuBar.height / 2);
            const row = Qt.point(fileMenu.x + 58, fileMenu.y + 18);
            return [[0, inside(210, 388)], [.11, title], [.19, title], [.27, row], [.34, row], [.48, onPhoto]];
        }
        const row = Qt.point(finder.x + 250 * size, finder.y + 119 * size);
        const app = Qt.point(finder.x + 410 * size, finder.y + 146 * size);
        return [[0, inside(410, 588)], [.14, onPhoto], [.2, onPhoto], [.32, row], [.36, row], [.48, app]];
    }
    cursor.x: along(path.map(stop => [stop[0], stop[1].x, stop[2]]))
    cursor.y: along(path.map(stop => [stop[0], stop[1].y, stop[2]]))
    cursor.opacity: along(drag ? [[0, 0], [.04, 1], [.61, 1], [.66, 0]] : [[0, 0], [.04, 1], [.56, 1], [.61, 0]])

    component Panel: Rectangle {
        default property alias rows: column.data
        height: column.height + 10
        visible: opacity > 0
        radius: 10
        color: "#2a2b31"
        border.color: "#5a5a5a"
        LessonShadow {
            radius: 10
        }
        Column {
            id: column
            x: 5
            y: 5
            width: parent.width - 10
        }
    }

    component Choice: Rectangle {
        id: row
        property alias text: name.text
        property alias key: key.text
        property bool lit: false
        width: parent?.width ?? 0
        height: 24
        radius: 5
        color: lit ? "#0a5fd1" : "transparent"
        Lesson.Label {
            id: name
            x: 10
            height: parent.height
            verticalAlignment: Text.AlignVCenter
            font.pixelSize: 13
        }
        Lesson.Label {
            id: key
            anchors.right: parent.right
            anchors.rightMargin: 10
            height: parent.height
            verticalAlignment: Text.AlignVCenter
            font.pixelSize: 13
        }
    }

    // The real Dock is hidden now. This one comes in where it was, or at the bottom when it hides by itself, over the
    // filmstrip as the real one would, and leaves once Finder is open.
    Rectangle {
        id: dock
        objectName: "lessonDock"
        readonly property real below: lesson.height - lesson.room.bottom
        readonly property real beside: Math.max(lesson.room.x, lesson.width - lesson.room.right)
        readonly property bool upright: beside >= 24
        readonly property real taken: Math.max(below, beside)
        readonly property real span: upright ? lesson.height - lesson.room.y : lesson.width
        readonly property real thick: Math.min(taken < 24 ? 28 : .8 * taken, (span - 16) * 72 / 568)
        readonly property real gap: taken < 24 ? 4 : Math.min(12, (taken - thick) * 2 / 3)
        readonly property real part: thick / 72

        // From 0 in its place to 1 out of the window.
        readonly property real away: lesson.along([[0, 1], [.09, 0], [.24, 0], [.34, 1]])
        readonly property real hidden: away * (thick + gap)
        readonly property point place: Qt.point(!upright ? (lesson.width - width) / 2 : lesson.room.x >= 24 ? gap : lesson.width - gap - width, upright ? lesson.room.y + (span - height) / 2 : lesson.height - gap - height)

        visible: lesson.drag && away < 1
        width: upright ? thick : 568 * part
        height: upright ? 568 * part : thick
        x: place.x + (!upright ? 0 : lesson.room.x >= 24 ? -hidden : hidden)
        y: place.y + (upright ? 0 : hidden)
        radius: 20 * part
        color: "#f52b2f49"
        border.color: "#38ffffff"

        Repeater {
            model: 8
            Rectangle {
                required property int index
                readonly property real place: (71 + 62 * index) * dock.part
                x: dock.upright ? 10 * dock.part : place
                y: dock.upright ? place : 10 * dock.part
                width: 52 * dock.part
                height: width
                radius: 12 * dock.part
                color: "#3dbec8f0"
            }
        }
        Image {
            id: finderIcon
            objectName: "lessonFinderIcon"
            // As wide as its neighbors, without the empty edge macOS leaves around an icon.
            x: 4 * dock.part
            y: x
            width: 64 * dock.part
            height: width
            source: "image://apps/color/com.apple.finder"
            sourceSize: Qt.size(256, 256)
            mipmap: true
            asynchronous: true
        }
    }

    Rectangle {
        id: finder
        objectName: "lessonFinder"
        readonly property real grown: lesson.drag ? lesson.along([[.14, .03], [.26, 1]]) : lesson.menu ? lesson.along([[.34, .96], [.38, 1]]) : 1
        // Out of its icon in the Dock.
        readonly property point origin: lesson.drag ? Qt.point((dock.place.x + finderIcon.x + finderIcon.width / 2 - x) / lesson.size, (dock.place.y + finderIcon.y + finderIcon.height / 2 - y) / lesson.size) : Qt.point(250, 110)

        x: Math.min(lesson.stand.x + 490 * lesson.unit, lesson.room.right - 500 * lesson.size - 8)
        y: Math.min(lesson.stand.y + 376 * lesson.unit, lesson.stand.bottom - 276 * lesson.size - 4)
        width: 500
        height: 276
        transform: [
            Scale {
                origin.x: finder.origin.x
                origin.y: finder.origin.y
                xScale: finder.grown
                yScale: finder.grown
            },
            Scale {
                xScale: lesson.size
                yScale: lesson.size
            }
        ]
        opacity: lesson.along(lesson.drag ? [[.14, 0], [.26, 1], [.6, 1], [.68, 0]] : lesson.menu ? [[.34, 0], [.38, 1], [.57, 1], [.64, 0]] : [[0, 0], [.06, 1], [.58, 1], [.66, 0]])
        visible: opacity > 0
        radius: 13
        color: "#24252b"

        LessonShadow {
            radius: 13
        }
        Rectangle {
            width: 122
            height: parent.height
            topLeftRadius: parent.radius
            bottomLeftRadius: parent.radius
            color: "#30323b"
            Rectangle {
                anchors.right: parent.right
                width: 1
                height: parent.height
                color: "#17181c"
            }
            Repeater {
                model: 3
                Rectangle {
                    required property int index
                    x: 14 + 18 * index
                    y: 15
                    width: 11
                    height: 11
                    radius: 5.5
                    color: "#74767f"
                }
            }
            Column {
                x: 16
                y: 42
                Repeater {
                    model: [qsTr("Favorites"), qsTr("Desktop"), qsTr("Downloads"), qsTr("Pictures")]
                    Lesson.Label {
                        required property string modelData
                        required property int index
                        height: 26
                        verticalAlignment: Text.AlignVCenter
                        text: modelData
                        color: index ? "white" : "#b0b2bb"
                        font.pixelSize: lesson.readable(index ? 12 : 10.5)
                        font.weight: index ? Font.Normal : Font.DemiBold
                    }
                }
            }
        }
        Lesson.Label {
            x: 140
            y: 10
            height: 26
            verticalAlignment: Text.AlignVCenter
            text: qsTr("Photos")
            font.pixelSize: 14
            font.weight: Font.Bold
        }
        Repeater {
            model: [2842, 2846, 2850, 2848, 2844, 2852]
            Image {
                required property int modelData
                required property int index
                x: 140 + 116 * (index % 3)
                y: index < 3 ? 46 : 154
                width: 104
                height: 70
                source: "scenes/tour/" + modelData + ".jpg"
                mipmap: true
                asynchronous: true
                Lesson.Label {
                    anchors.horizontalCenter: parent.horizontalCenter
                    y: parent.height
                    height: 18
                    verticalAlignment: Text.AlignVCenter
                    text: "IMG_" + parent.modelData
                    font.pixelSize: lesson.readable(10.5)
                }
            }
        }
        Rectangle {
            anchors.fill: parent
            radius: parent.radius
            color: "transparent"
            border.color: "#5a5a5a"
        }

        Panel {
            objectName: "lessonMenu"
            x: 192
            y: 84
            width: 170
            opacity: lesson.way === "right" ? lesson.along([[.19, 0], [.19, 1], [.55, 1], [.57, 0]]) : 0
            Choice {
                text: qsTr("Open")
            }
            Choice {
                text: qsTr("Open With")
                key: "›"
                lit: lesson.time >= .3
            }
            Choice {
                text: qsTr("Get Info")
            }
        }
        Panel {
            objectName: "lessonOpenWith"
            x: 360
            y: 108
            width: 130
            opacity: lesson.way === "right" ? lesson.along([[.36, 0], [.36, 1], [.55, 1], [.57, 0]]) : 0
            Choice {
                text: qsTr("Preview")
            }
            Choice {
                objectName: "lessonShotView"
                text: "ShotView"
                lit: lesson.time >= .44
            }
        }
    }

    Rectangle {
        id: menuBar
        objectName: "lessonMenuBar"
        // A menu bar that hides by itself leaves no height to read.
        height: lesson.room.y >= 20 ? lesson.room.y : 28
        width: parent.width
        y: lesson.along([[.1, -height], [.15, 0], [.42, 0], [.48, -height]])
        visible: lesson.menu && y > -height
        color: "#db141624"
        Repeater {
            id: titles
            model: ["ShotView", qsTr("File"), qsTr("Edit"), qsTr("View"), qsTr("Go"), qsTr("Photo"), qsTr("Window"), qsTr("Help")]
            Lesson.Label {
                required property string modelData
                required property int index
                readonly property Item before: index ? titles.itemAt(index - 1) : null
                objectName: index === 1 ? "lessonFile" : ""
                x: before ? before.x + before.width : 14
                height: menuBar.height
                leftPadding: 9
                rightPadding: 9
                verticalAlignment: Text.AlignVCenter
                text: modelData
                font.pixelSize: 13
                font.weight: index ? Font.Normal : Font.Bold
            }
        }
    }
    // Its place in the bar, for the menu and the pointer.
    readonly property Item file: titles.count > 1 ? titles.itemAt(1) : menuBar

    Panel {
        id: fileMenu
        objectName: "lessonFileMenu"
        x: lesson.file.x
        y: menuBar.height + 2
        width: 200
        opacity: lesson.menu ? lesson.along([[.18, 0], [.18, 1], [.33, 1], [.35, 0]]) : 0
        // The names and keys of the real menu, in MacMenuBar.
        Choice {
            objectName: "lessonOpenPhoto"
            text: qsTr("Open Photo…")
            key: "⌘O"
            lit: lesson.time >= .23
        }
        Choice {
            text: qsTr("Open Folder…")
            key: "⇧⌘O"
        }
        Choice {
            text: qsTr("Recent Folders")
            key: "›"
        }
    }

    // The photo on its way: under the pointer, then in the landscape's place.
    Image {
        objectName: "lessonPhoto"
        readonly property real carried: lesson.drag ? lesson.along([[.37, 0, true], [.57, 1]]) : 0
        readonly property real opened: lesson.along(lesson.drag ? [[.61, 0], [.73, 1]] : [[.56, 0], [.69, 1]])
        readonly property rect held: Qt.rect(lesson.drop.x - 75 * lesson.size, lesson.drop.y - 50 * lesson.size, 150 * lesson.size, 100 * lesson.size)
        readonly property rect spot: Rects.between(Rects.between(lesson.thumb, held, carried), lesson.stand, opened)
        x: spot.x
        y: spot.y
        width: spot.width
        height: spot.height
        opacity: lesson.along(lesson.drag ? [[.37, 0], [.37, 1], [.93, 1, true], [1, 0]] : [[.56, 0], [.56, 1], [.93, 1, true], [1, 0]])
        visible: opacity > 0
        source: "scenes/tour/large-2842.jpg"
        sourceSize.width: Math.min(1600, Math.ceil(Screen.width * Screen.devicePixelRatio))
        mipmap: true
        asynchronous: true
        LessonShadow {
            visible: lesson.drag
            // Gone before the photo comes near the filmstrip.
            opacity: 1 - 4 * parent.opened
        }
    }
}
