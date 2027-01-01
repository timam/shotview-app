pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls.Basic

// What the camera and the file say about the open photo, beside it or below it: its name as the title,
// the camera, the settings, the file, then the map. Between photos only the map comes and goes.
Item {
    id: info

    // The file name, then a label and its value on each line. Keeps the last photo's until the next are read.
    required property string details
    // Maker and name, with the lines of its drawing if there is one.
    required property var camera
    // Longitude and latitude. Zero and zero without a place.
    required property point place
    property string region
    // Draws the map, or null for none.
    property var map: null
    // False while maps are hidden. Then the layout is that of a photo without a place.
    property bool maps: true
    // A picture with the photo's own color in its corner.
    property string tone
    required property bool shown
    required property bool animate
    // False in a rush: the next photo's details are there at once.
    property bool calm: false
    required property bool compact
    required property bool below
    // Room for the window's header, whose buttons stay free.
    property int header: 0
    // The air between the photo and the details beside it.
    property int gap: 56
    readonly property bool moves: animate && calm && shown

    // The details on screen. While photos rush past, they change at most every 90 ms.
    property var seen: ({
            lines: [""],
            camera: {},
            region: "",
            place: Qt.point(0, 0)
        })
    readonly property string fileName: seen.lines[0]
    readonly property string stem: fileName.replace(/(.)\.[^.]+$/, "$1")
    readonly property var values: {
        const found = {};
        for (const line of seen.lines.slice(1)) {
            const at = line.indexOf("  ");
            found[line.slice(0, at).toUpperCase()] = line.slice(at + 2);
        }
        return found;
    }
    readonly property var figures: {
        const found = {};
        for (const name of ["SHUTTER", "APERTURE", "ISO", "PIXELS"])
            if (values[name])
                found[name] = {
                    label: name,
                    text: cut(values[name], 18)
                };
        if (values.SIZE)
            found.SIZE = {
                label: stem === fileName ? "SIZE" : cut(fileName.slice(stem.length + 1).toUpperCase(), 8),
                text: values.SIZE
            };
        const comma = (values.TAKEN ?? "").lastIndexOf(", ");
        if (comma > 0)
            found.TAKEN = {
                label: values.TAKEN.slice(0, comma).toUpperCase(),
                text: values.TAKEN.slice(comma + 2)
            };
        else if (values.MODIFIED)
            found.TAKEN = {
                label: qsTr("MODIFIED"),
                text: values.MODIFIED.replace(/, [^,]*$/, "")
            };
        return found;
    }
    // The camera's name in two parts, the thin one first: "Canon" and "EOS R5", "iPhone" and "16 Pro".
    readonly property list<string> heading: {
        const name = cut(seen.camera.name || values.CAMERA || "", 32);
        const maker = cut(seen.camera.maker || values.MAKER || "", 24);
        if (!name && !maker)
            return fileName ? [qsTr("Unknown"), qsTr("camera")] : ["", ""];
        if (!name || maker)
            return [name ? maker : "", name || maker];
        const space = name.indexOf(" ");
        return space < 0 ? ["", name] : [name.slice(0, space), name.slice(space + 1)];
    }
    readonly property string lens: cut(values.LENS ?? "", 120)
    readonly property bool located: seen.place.x !== 0 || seen.place.y !== 0
    readonly property bool mapped: located && maps
    readonly property bool measured: !!(figures.SHUTTER || figures.APERTURE || figures.ISO)

    // Below the photo and wide enough for the map at the right. Its room stays free without one.
    readonly property bool split: below && width >= 456
    readonly property bool small: compact || below
    readonly property real closeTop: below ? 8 : Math.max(compact ? 24 : 78, header ? header + 4 : 0)
    // From the top: the name on the close button's line, the camera, the settings and the file, each above a line.
    readonly property real titleRule: closeTop + (small ? 36 : 42)
    readonly property real cameraTop: titleRule + (small ? 20 : 30)
    readonly property real rule: cameraTop + drawing.height + (small ? 20 : 30)
    // Without settings the file moves up, except where the coordinates stand beside them.
    readonly property bool roomy: measured || below && located
    readonly property real fileRule: rule + (!roomy ? 0 : small ? 72 : 88)
    readonly property real fileBase: fileRule + (small ? 44 : 50)
    readonly property real sideTop: below ? titleRule + 18 : fileBase + 26
    readonly property real sideBottom: below ? fileRule - 18 : page.height - 34
    // Where the map goes, and its point for the photo. Empty without a place or without room.
    readonly property rect mapArea: {
        if (!mapped || page.height > height && !below || below && width < 456)
            return Qt.rect(0, 0, 0, 0);
        if (below)
            return Qt.rect(256, titleRule + 4, width - 256, fileRule - titleRule - 8);
        const top = fileBase + 6;
        const bottom = page.height - 30;
        return bottom - top < 160 ? Qt.rect(0, 0, 0, 0) : Qt.rect(0, top, width, bottom - top);
    }
    readonly property point spot: Qt.point(below ? width - 150 : Math.round(width * .425), Math.round(mapArea.y + mapArea.height * .52))

    // The map's picture goes on from there, to where the photo's room ends and past the window's edge.
    readonly property rect mapView: {
        if (!mapArea.width)
            return Qt.rect(0, 0, 0, 0);
        const left = below ? mapArea.x : 9 - gap;
        return Qt.rect(left, mapArea.y, Math.round(width) + 43 - left, mapArea.height);
    }
    readonly property string mapStage: {
        const state = map?.state ?? "waiting";
        if (!mapArea.width)
            return "hidden";
        return map?.isFor(seen.place) ? state : "waiting";
    }

    signal closed
    // The value with the keyboard focus is gone.
    signal focusLeft

    function focused(): bool {
        for (let item = Window.activeFocusItem; item; item = item.parent)
            if (item === info)
                return Window.activeFocusItem.visible;
        return false;
    }

    function follow() {
        if (shown && mapArea.width)
            map?.show(seen.place, Qt.size(mapView.width, mapView.height), Qt.point(spot.x - mapView.x, spot.y - mapView.y), Screen.devicePixelRatio);
        else
            map?.hide();
    }

    // The keyboard may reach a value that is scrolled away.
    function reveal() {
        const item = Window.activeFocusItem;
        if (!scroll.interactive || !focused() || !(item.marked || item.visualFocus))
            return;
        const box = item.mapToItem(page, 0, 0, item.width, item.height);
        const top = Math.min(scroll.contentY, box.y - 12);
        scroll.contentY = Math.max(0, Math.min(page.height - scroll.height, Math.max(top, box.y + box.height + 12 - scroll.height)));
    }

    function show() {
        if (pause.running) {
            pause.late = true;
            return;
        }
        const had = focused();
        seen = {
            lines: details.split("\n"),
            camera: camera ?? {},
            region,
            place: Qt.point(place.x, place.y)
        };
        pause.start();
        if (had && !focused())
            focusLeft();
    }
    function later() {
        // All of a photo's details arrive together, but one property after another.
        Qt.callLater(show);
    }

    // Files can hold names of any length.
    function cut(text: string, most: int): string {
        text = text.trim();
        return text.length > most ? text.slice(0, most - 1) + "…" : text;
    }

    // The narrowest room in which the text takes no more lines, so that they are about as long as each other.
    function balanced(text: string, room: real): real {
        const words = text.split(" ").map(word => lensMetrics.advanceWidth(word));
        const space = lensMetrics.advanceWidth(" ");
        const lines = width => {
            let count = 1;
            let end = -space;
            for (const word of words) {
                if (end > 0 && end + space + word > width) {
                    count++;
                    end = -space;
                }
                end += space + word;
            }
            return count;
        };
        const most = lines(room);
        const least = Math.max(...words);
        let width = room;
        while (width - 4 > least && lines(width - 4) === most)
            width -= 4;
        return width;
    }

    onDetailsChanged: later()
    onCameraChanged: later()
    onPlaceChanged: later()
    onRegionChanged: later()
    onSeenChanged: Qt.callLater(follow)
    onShownChanged: Qt.callLater(follow)
    onMapViewChanged: Qt.callLater(follow)
    onSpotChanged: Qt.callLater(follow)
    onMapChanged: Qt.callLater(follow)
    Screen.onDevicePixelRatioChanged: Qt.callLater(follow)
    Window.onActiveFocusItemChanged: Qt.callLater(reveal)
    Component.onCompleted: show()
    Timer {
        id: pause
        // Something came while it ran.
        property bool late: false
        interval: 90
        onTriggered: {
            if (!late)
                return;
            late = false;
            info.show();
        }
    }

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

    FontMetrics {
        id: lensMetrics
        font: lensText.font
    }
    FontMetrics {
        id: thinMetrics
        font.family: fileText.thinFace
        font.pixelSize: 100
        font.weight: Font.Light
    }
    FontMetrics {
        id: sideMetrics
        font: gpsText.font
    }
    // At most three lines, or two under a long name.
    TextMetrics {
        id: shortLens
        font: lensText.font
        text: info.lens
        elide: Text.ElideRight
        elideWidth: title.width * (title.crowded ? 1.6 : 2.6)
    }
    TextMetrics {
        id: shortName
        font: fileText.font
        text: info.stem
        elide: Text.ElideRight
        elideWidth: fileText.room
    }

    // A click on the details doesn't reach a zoomed photo under them.
    MouseArea {
        anchors.fill: parent
        anchors.topMargin: info.header
    }
    // Beside the text's room, since the map goes on past it.
    Item {
        x: -info.gap
        width: parent.width + info.gap + 43
        height: parent.height
        clip: scroll.interactive
        PlaceMap {
            id: placeMap
            objectName: "placeMap"
            transform: Translate {
                // Whole pixels, or the fine lines would blur.
                x: info.gap + Math.round(info.x) - info.x
                y: -scroll.contentY
            }
            stage: info.mapStage
            picture: info.map?.picture ?? ""
            frame: info.map?.frame ?? Qt.rect(0, 0, 0, 0)
            view: info.mapView
            spot: Qt.point(info.spot.x - info.mapView.x, info.spot.y - info.mapView.y)
            animate: info.animate
            // While the details open, the last photo's map must not show again.
            calm: info.moves && info.opacity === 1
            Accessible.role: Accessible.Graphic
            Accessible.name: placeName.label
            Accessible.ignored: !visible || placeName.visible
        }
    }
    Flickable {
        id: scroll
        anchors.fill: parent
        // Names start 2 to the left, and a comma at the right edge ends past it. Neither must be clipped.
        anchors.leftMargin: -2
        anchors.rightMargin: -1
        contentHeight: page.height
        interactive: contentHeight > height
        boundsBehavior: Flickable.StopAtBounds
        clip: interactive

        Item {
            id: page
            objectName: "infoPage"
            x: 2
            width: scroll.width - 3
            // In a low window the coordinates still need their length.
            height: info.below ? 340 : Math.max(scroll.height, info.fileBase + 34, info.located ? info.sideTop + side.gpsLength + 34 : 0)

            PhotoButton {
                objectName: "infoClose"
                x: page.width - width + (info.below ? 2 : 10)
                y: info.closeTop - 10
                glyph: "close"
                glyphSize: 16
                hint: qsTr("Close")
                onClicked: info.closed()
            }

            PhotoText {
                id: fileText
                readonly property real room: page.width - 44
                objectName: "infoName"
                x: -1
                // The capitals are .708 high, and share their middle with the close button's cross.
                base: info.closeTop + 8 + font.pixelSize * .354
                font.family: thinFace
                font.weight: Font.Light
                font.letterSpacing: -.3
                // Not below 20, which is too small for the thin typeface.
                font.pixelSize: Math.max(20, Math.min(info.small ? 24 : 28, Math.floor(room * 100 / Math.max(1, thinMetrics.advanceWidth(info.stem)))))
                moves: info.moves
                Accessible.name: info.fileName
                parts: [
                    {
                        text: shortName.elidedText
                    }
                ]
                HoverHandler {
                    id: fileHover
                }
                WholeName {
                    visible: fileHover.hovered
                }
            }
            Rule {
                objectName: "infoTitleRule"
                y: info.titleRule
            }

            CameraDrawing {
                id: drawing
                objectName: "infoDrawing"
                y: info.cameraTop
                width: Math.min(info.small ? 150 : 180, page.width * (info.compact ? .44 : .5))
                height: info.small ? 106 : 127
                art: info.seen.camera
                animate: info.moves
            }

            Item {
                id: title
                readonly property bool crowded: info.heading[0].length + info.heading[1].length > 24
                x: drawing.width + (info.below ? 18 : info.compact ? 24 : 30)
                y: drawing.y + (drawing.height - nameText.contentHeight - (lensText.words ? 6 + lensText.contentHeight : 0)) / 2
                width: Math.min(150, page.width - x - (info.below ? 32 : 0))

                PhotoText {
                    id: nameText
                    objectName: "infoCamera"
                    // The letters stand in the middle of a line's room.
                    base: font.pixelSize + (spacing - font.pixelSize * 1.366) / 2
                    width: title.width
                    wrapMode: TextEdit.Wrap
                    font.pixelSize: (info.small ? 20 : 24) - (title.crowded ? info.small ? 2 : 4 : 0)
                    font.letterSpacing: -.2
                    spacing: Math.round(font.pixelSize * 1.22)
                    moves: info.moves
                    parts: [
                        {
                            text: info.heading[0] + (info.heading[0] ? "\n" : ""),
                            css: "font-family:'" + thinFace + "';font-weight:300"
                        },
                        {
                            text: info.heading[1]
                        }
                    ]
                }
                PhotoText {
                    id: lensText
                    objectName: "infoLENS"
                    base: nameText.contentHeight + 6 + font.pixelSize + 1
                    width: info.balanced(words, title.width) + 1
                    wrapMode: TextEdit.Wrap
                    font.pixelSize: info.small ? 12 : 13
                    font.weight: Font.Medium
                    spacing: info.small ? 17 : 20
                    label: "LENS"
                    moves: info.moves
                    parts: [
                        {
                            text: shortLens.elidedText,
                            alpha: .82
                        }
                    ]
                }
            }

            Rule {
                objectName: "infoRule"
                y: info.rule
                // Short of the map, or of the coordinates.
                width: !info.below || !info.roomy ? page.width : info.split ? 232 : page.width - 28
            }
            PhotoFigures {
                objectName: "infoSettings"
                names: ["SHUTTER", "APERTURE", "ISO"]
                values: info.figures
                moves: info.moves
                thin: true
                size: info.below ? 28 : info.compact ? 30 : 36
                smallSize: info.small ? 17 : 20
                smallAlpha: .88
                letterSpacing: -.5
                column: info.below ? 84 : page.width / 3
                width: info.split ? 250 : page.width - (info.below ? 20 : 0)
                height: page.height
                labelBase: info.rule + (info.small ? 25 : 31)
                figureBase: info.rule + (info.small ? 54 : 64)
            }
            Rule {
                objectName: "infoFileRule"
                y: info.fileRule
                visible: info.roomy
            }
            PhotoFigures {
                objectName: "infoFile"
                names: ["TAKEN", "PIXELS", "SIZE"]
                values: info.figures
                moves: info.moves
                size: 17
                smallSize: 12
                column: info.below ? Math.min(200, page.width * .3623) : page.width / 3
                width: page.width
                height: page.height
                labelBase: info.fileBase - 19
                figureBase: info.fileBase
            }

            PhotoText {
                id: placeName
                objectName: "mapName"
                readonly property bool before: info.map?.nameLeft ?? false
                x: placeMap.x + placeMap.middle.x + (before ? -14 - width : 14)
                // The letters stand in the middle of a line's room, which starts 2 below the point.
                base: placeMap.y + placeMap.middle.y + 15 + font.pixelSize * .317
                visible: words !== "" && placeMap.visible
                opacity: placeMap.opacity * Math.min(1, placeMap.reach / 120)
                font.pixelSize: 20
                font.letterSpacing: -.2
                spacing: 26
                horizontalAlignment: before ? TextEdit.AlignRight : TextEdit.AlignLeft
                label: qsTr("Map.") + (words || info.seen.region ? " " + qsTr("Taken at %1.").arg([words.replace("\n", " "), info.seen.region].filter(part => part).join(", ")) : "")
                Accessible.name: label
                parts: [
                    {
                        text: info.map?.name ?? ""
                    }
                ]
            }
            MapCross {
                id: cross
                objectName: "mapCross"
                x: info.spot.x
                y: info.spot.y
                stage: info.mapStage
                animate: info.animate
                west: info.below ? 113 : x - 13
                east: page.width - x - 14
                north: y - info.mapArea.y - (info.below ? 6 : 10)
                south: info.mapArea.y + info.mapArea.height - y - 4
                coordinates: info.values.GPS ?? ""
                region: info.cut(info.seen.region, 60)
                compact: info.compact
                below: info.below
                onRetried: info.map.retry()
                onFocusLeft: info.focusLeft()
            }

            // The photo's point. The map goes under it.
            Item {
                objectName: "infoDot"
                visible: info.mapArea.width > 0
                x: info.spot.x - 9
                y: info.spot.y - 9
                width: 18
                height: 18
                Rectangle {
                    anchors.fill: parent
                    radius: 9
                    visible: info.mapStage !== "failed"
                    color: "#99000000"
                }
                // Its corners end under the white ring.
                Item {
                    anchors.centerIn: parent
                    width: 10
                    height: 10
                    clip: true
                    Image {
                        width: 30
                        height: 30
                        smooth: false
                        asynchronous: true
                        retainWhileLoading: true
                        source: info.tone
                    }
                }
                Rectangle {
                    anchors.fill: parent
                    anchors.margins: 2
                    radius: 7
                    color: "transparent"
                    border.width: 2
                    border.color: "white"
                }
            }

            // Region and coordinates, upwards along the right edge, as one text for screen readers. When the map
            // opens, they are written from below.
            Item {
                x: page.width - 20
                y: info.sideBottom + 3 - height
                width: 24
                height: (side.long + 6) * placeMap.opened
                clip: placeMap.opening
                Item {
                    id: side
                    readonly property real long: info.sideBottom - info.sideTop
                    // The last letter's spacing stands outside.
                    readonly property real gpsLength: gpsText.implicitWidth - 1.5
                    // The whole region, or its country, or neither: what fits.
                    readonly property string region: {
                        const whole = info.below ? "" : info.cut(info.seen.region, 60).toUpperCase();
                        return [whole, whole.replace(/^.*, /, "")].find(text => sideMetrics.advanceWidth(text) <= long - gpsLength - 36) ?? "";
                    }
                    visible: info.located && info.mapStage !== "failed"
                    x: 20
                    y: parent.height - 3
                    width: long
                    height: 1
                    rotation: -90
                    transformOrigin: Item.TopLeft

                    SideText {
                        id: regionText
                        objectName: "infoRegion"
                        parts: [
                            {
                                text: side.region,
                                alpha: .88
                            }
                        ]
                    }
                    Rectangle {
                        objectName: "infoHairline"
                        x: regionText.words ? regionText.width - 1.5 + 12 : 0
                        y: -4
                        width: Math.max(0, side.long - side.gpsLength - 12 - x)
                        height: 1
                        color: "#4dffffff"
                    }
                    SideText {
                        id: gpsText
                        objectName: "infoGPS"
                        x: side.long - side.gpsLength
                        activeFocusOnTab: true
                        Accessible.ignored: false
                        label: [qsTr("Place"), info.seen.region].join(" ").trim()
                        parts: [
                            {
                                text: info.values.GPS ?? "",
                                alpha: .88
                            }
                        ]
                    }
                }
            }
        }
    }

    component Rule: Rectangle {
        width: page.width
        height: 1
        color: "#33ffffff"
    }

    component SideText: PhotoText {
        caption: true
        moves: info.moves
    }

    component WholeName: ToolTip {
        y: parent.height + 4
        delay: 600
        padding: 5
        horizontalPadding: 9
        background: Rectangle {
            radius: 2
            color: "#101012"
            border.color: "#17ffffff"
        }
        contentItem: Text {
            text: info.fileName
            textFormat: Text.PlainText
            wrapMode: Text.WrapAnywhere
            color: "#fafafa"
            font.pixelSize: 12
            font.weight: Font.Medium
        }
    }
}
