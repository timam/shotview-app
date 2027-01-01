pragma ComponentBehavior: Bound

import QtQuick

// ShotView's question in the filmstrip, then the one macOS asks.
Lesson {
    id: lesson

    // Where the filmstrip draws YES.
    required property point yes
    // What the filmstrip shows, named as in DefaultViewer.
    // Standing still, it keeps the tour's words, or DONE would be gone for good.
    readonly property string step: !animate || time < .14 || time >= .93 ? "" : time < .39 ? "ask" : time < .7 ? "waiting" : "done"
    // The pointer is on YES.
    readonly property bool lit: time >= .26

    length: 9000
    still: .55
    Accessible.role: Accessible.StaticText
    Accessible.name: qsTr("When ShotView asks to always open JPEG, choose YES, then “Use ShotView” in the window macOS shows.")

    readonly property point rest: Qt.point(stand.x + 770 * unit, stand.y + 608 * unit)
    // Beside the middle, so that the words stay readable.
    readonly property point onUse: Qt.point(mac.x + 196 * mac.scale, mac.y + (rows.y + use.parent.y + use.y + 14) * mac.scale)
    readonly property var path: [[.12, rest], [.3, Qt.point(yes.x + 8, yes.y + 4)], [.38, Qt.point(yes.x + 8, yes.y + 4)], [.56, onUse], [.69, onUse], [.84, rest]]
    cursor.x: along(path.map(stop => [stop[0], stop[1].x]))
    cursor.y: along(path.map(stop => [stop[0], stop[1].y]))
    cursor.opacity: along([[0, 0], [.04, 1], [.94, 1, true], [1, 0]])

    component Words: Lesson.Label {
        width: parent?.width ?? 0
        leftPadding: 4
        rightPadding: 4
        color: "#e4e4e4"
        font.pixelSize: 11
        lineHeight: 14
        lineHeightMode: Text.FixedHeight
        wrapMode: Text.WordWrap
    }
    component Answer: Rectangle {
        property alias text: name.text
        width: parent?.width ?? 0
        height: 24
        radius: 12
        color: "#303030"
        Lesson.Label {
            id: name
            anchors.centerIn: parent
            color: "#e4e4e4"
            font.pixelSize: 11
        }
    }

    Rectangle {
        id: mac
        objectName: "lessonMac"
        width: 260
        height: rows.height + 31
        // It keeps a little room for its shadow above the filmstrip.
        scale: lesson.fit(.8, height + 10) * lesson.along([[.39, .97], [.42, 1]])
        transformOrigin: Item.TopLeft
        x: lesson.stand.x + (lesson.stand.width - width * scale) / 2
        y: Math.min(lesson.stand.y + 372 * lesson.unit, lesson.stand.bottom - (height + 10) * scale)
        opacity: lesson.along([[.39, 0], [.42, 1], [.68, 1], [.7, 0]])
        visible: opacity > 0
        radius: 20
        color: "#1f1f1f"
        border.color: "#5a5a5a"

        LessonShadow {
            radius: 20
        }
        Column {
            id: rows
            x: 14
            y: 18
            width: 232
            spacing: 10
            Image {
                width: 46
                height: 46
                source: "qrc:/qt/qml/ShotView/icons/mark.svg"
                sourceSize: Qt.size(184, 184)
                mipmap: true
            }
            Words {
                text: qsTr("Do you want all documents with the extensions “.jpeg” and “.jpg” to open with “ShotView”, or to keep using “Preview”?")
                font.weight: Font.Bold
            }
            Words {
                text: qsTr("The application “ShotView” requested this change.")
            }
            Column {
                width: parent.width
                spacing: 5
                Answer {
                    id: use
                    objectName: "lessonUse"
                    text: qsTr("Use “ShotView”")
                    color: lesson.time >= .66 ? "#0a5fd1" : "#303030"
                }
                Answer {
                    text: qsTr("Keep “Preview”")
                }
            }
        }
    }
}
