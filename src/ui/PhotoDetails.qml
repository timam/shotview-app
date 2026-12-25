pragma ComponentBehavior: Bound

import QtQuick

// What the file and the camera say about the open photo, beside it or below it.
Item {
    id: info

    // The file name, then a label and its value on each line. Keeps the last photo's until the next are read.
    required property string details
    required property bool shown
    required property bool animate
    required property bool compact
    required property real maxHeight
    readonly property string typeface: Qt.platform.os === "osx" ? "Avenir Next" : "Segoe UI"
    // The details on screen. While photos rush past, they change at most every 90 ms and without movement.
    property string lines
    property bool rushed: false
    readonly property bool moves: animate && shown && !rushed
    readonly property var values: {
        const found = {};
        for (const line of lines.split("\n").slice(1)) {
            const at = line.indexOf("  ");
            found[line.slice(0, at).toUpperCase()] = line.slice(at + 2);
        }
        return found;
    }

    signal closed

    function show() {
        if (lines === details)
            return;
        lines = details;
        gap.restart();
    }

    // Where the characters that differ start and end. Digits alone may differ inside a word;
    // otherwise only whole words stay, on the side the text is aligned to.
    function changed(was: string, now: string, alignedRight: bool): list<int> {
        const most = Math.min(was.length, now.length);
        let start = 0;
        let kept = 0;
        while (start < most && was[start] === now[start])
            start++;
        while (kept < most - start && was[was.length - 1 - kept] === now[now.length - 1 - kept])
            kept++;
        if (was.replace(/\d/g, "0") !== now.replace(/\d/g, "0")) {
            while (start && (alignedRight || !" _".includes(now[start - 1])))
                start--;
            while (kept && (!alignedRight || now[now.length - kept] !== " "))
                kept--;
        }
        return [start, now.length - kept];
    }

    onDetailsChanged: {
        rushed = rush.running;
        rush.restart();
        if (!gap.running)
            show();
    }
    Component.onCompleted: show()
    Timer {
        id: rush
        interval: 200
    }
    Timer {
        id: gap
        interval: 90
        onTriggered: info.show()
    }
    height: Math.min(maxHeight, column.height)
    visible: opacity > 0
    enabled: shown
    opacity: shown ? 1 : 0
    Accessible.role: Accessible.Grouping
    Accessible.name: qsTr("Photo information")
    Behavior on opacity {
        enabled: info.animate
        NumberAnimation {
            duration: 220
        }
    }

    // A click beside the photo closes the viewer, but not one on its details.
    MouseArea {
        anchors.fill: parent
    }
    Flickable {
        anchors.fill: parent
        contentHeight: column.height
        interactive: contentHeight > height
        boundsBehavior: Flickable.StopAtBounds
        clip: true

        Column {
            id: column
            width: parent.width

            Item {
                width: parent.width
                height: info.compact ? 38 : 52
                Text {
                    objectName: "infoName"
                    anchors.verticalCenter: parent.verticalCenter
                    width: parent.width - 44
                    text: info.lines.split("\n")[0]
                    textFormat: Text.PlainText
                    elide: Text.ElideMiddle
                    color: "white"
                    font.family: info.typeface
                    font.pixelSize: info.compact ? 17 : 22
                    font.weight: Font.DemiBold
                    Fresh {
                        now: parent.text
                        face: parent.font
                    }
                }
                PhotoButton {
                    objectName: "infoClose"
                    anchors.right: parent.right
                    anchors.rightMargin: -10
                    anchors.verticalCenter: parent.verticalCenter
                    glyph: "close"
                    glyphSize: 16
                    hint: qsTr("Close")
                    onClicked: info.closed()
                }
            }
            // Every line keeps its place, also when a photo doesn't record it, so the others never move.
            Repeater {
                model: ["TAKEN", "PIXELS", "SIZE", "CAMERA", "LENS", "SHUTTER", "APERTURE", "ISO", "GPS"]
                Item {
                    id: row
                    required property string modelData
                    required property int index
                    readonly property string latest: info.values[modelData] ?? (index ? "" : info.values.MODIFIED ?? "")
                    // A thin line stands above the file's lines, and above the camera's.
                    readonly property bool first: index === 0 || index === 3
                    readonly property int lead: !first ? 0 : (index ? (info.compact ? 7 : 16) : 0) + (info.compact ? 4 : 8)
                    onLatestChanged: {
                        if (latest)
                            value.text = latest; // A missing value fades out with its last text.
                    }
                    width: column.width
                    height: lead + Math.max(info.compact ? 24 : 33, value.height + 6)
                    Rectangle {
                        visible: row.first && opacity > 0
                        y: row.lead - (info.compact ? 4 : 8)
                        width: parent.width
                        height: 1
                        color: "#40ffffff"
                        opacity: !row.index || ["CAMERA", "LENS", "SHUTTER", "APERTURE", "ISO", "GPS"].some(name => name in info.values) ? 1 : 0
                        Fade on opacity {}
                    }
                    Item {
                        objectName: "info" + row.modelData
                        anchors.fill: parent
                        visible: opacity > 0
                        opacity: row.latest ? 1 : 0
                        Fade on opacity {}
                        Text {
                            id: label
                            anchors.baseline: value.baseline
                            text: !row.index && info.values.MODIFIED ? "MODIFIED" : row.modelData
                            textFormat: Text.PlainText
                            color: "#d9ffffff"
                            font.family: info.typeface
                            font.pixelSize: 11
                            font.weight: Font.DemiBold
                            font.letterSpacing: 1.4
                            Fresh {
                                now: label.text
                                face: label.font
                            }
                        }
                        TextEdit {
                            id: value
                            y: row.lead + ((info.compact ? 24 : 33) - font.pixelSize * 1.366) / 2
                            anchors.right: parent.right
                            width: parent.width - label.width - 20
                            readOnly: true
                            selectByMouse: true
                            horizontalAlignment: TextEdit.AlignRight
                            wrapMode: TextEdit.Wrap
                            textFormat: TextEdit.PlainText
                            color: "white"
                            selectionColor: "#59ffffff"
                            font.family: info.typeface
                            font.pixelSize: info.compact ? 14 : 16
                            font.weight: Font.Medium
                            Accessible.name: label.text + " " + text
                            Fresh {
                                alignedRight: true
                                now: value.text
                                face: value.font
                            }
                        }
                    }
                }
            }
        }
    }

    component Fade: Behavior {
        enabled: info.moves
        NumberAnimation {
            duration: 200
            easing.type: Easing.OutCubic
        }
    }

    // Lies over the characters that just changed and clears, so that they brighten to white.
    component Fresh: Rectangle {
        id: fresh
        required property string now
        required property font face
        property bool alignedRight: false
        property string was
        objectName: "fresh"
        height: parent.height
        color: "#0d0e13" // The backdrop, which is solid behind the details.
        opacity: 0
        onNowChanged: {
            const [start, end] = info.changed(was, now, alignedRight);
            was = now;
            light.stop();
            opacity = 0;
            if (!info.moves)
                return;
            // Text that wraps or is cut brightens whole.
            const whole = metrics.advanceWidth(now) > parent.width;
            const from = metrics.advanceWidth(now.slice(0, start));
            width = whole ? parent.width : metrics.advanceWidth(now.slice(0, end)) - from;
            x = whole ? 0 : from + (alignedRight ? parent.width - metrics.advanceWidth(now) : 0);
            light.start();
        }
        FontMetrics {
            id: metrics
            font: fresh.face
        }
        NumberAnimation {
            id: light
            target: fresh
            property: "opacity"
            from: .6
            to: 0
            duration: 200
            easing.type: Easing.OutCubic
        }
    }
}
