pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls.Basic

// What the camera and the file say about the open photo, beside it or below it. The camera comes first;
// what the photo doesn't record leaves its room to the others.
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
        return found;
    }
    // The camera's name in two parts, the thin one first: "Canon" and "EOS R5", "iPhone" and "16 Pro".
    readonly property list<string> heading: {
        const name = cut(seen.camera.name || values.CAMERA || "", 48);
        const maker = cut(seen.camera.maker || values.MAKER || "", 32);
        if (!name || maker)
            return [name ? maker : "", name || maker];
        const space = name.indexOf(" ");
        return space < 0 ? ["", name] : [name.slice(0, space), name.slice(space + 1)];
    }
    readonly property string lens: cut(values.LENS ?? "", 120)
    readonly property bool located: seen.place.x !== 0 || seen.place.y !== 0
    readonly property bool mapped: located && maps
    readonly property bool drawn: (seen.camera.lines?.length ?? 0) > 0
    readonly property bool titled: heading[1] !== "" || lens !== ""
    readonly property bool measured: !!(figures.SHUTTER || figures.APERTURE || figures.ISO)
    // Nothing but the place, whose map then takes the whole height.
    readonly property bool lone: !titled && !measured
    // Only the file is known, so its name stands on top and its size is large.
    readonly property bool bare: lone && !mapped

    // Without a map, the camera grows into its room, and words alone stand in the middle.
    readonly property bool large: drawn && !mapped && !below && (located ? lowestRule >= 372 : page.height >= 560)
    readonly property bool centered: !drawn && !mapped
    readonly property int air: compact || below ? 18 : 24
    readonly property real closeTop: below ? 0 : Math.max(compact ? 24 : 78, header ? header + 4 : 0)
    // The line above the settings, with a place. Where neither camera nor lens stands above, the close button ends there.
    readonly property real upperRule: !titled ? closeTop + 16 : compact ? 196 : 296
    readonly property real rule: {
        if (below)
            return bare ? 160 : 148;
        if (large || centered) {
            const middle = page.height / 2;
            const free = Math.round(compact ? Math.min(middle + (large ? 130 : 12), page.height - 215) : middle + (large ? 152 : 12));
            return located ? Math.max(upperRule, Math.min(free, lowestRule)) : free;
        }
        return upperRule;
    }
    // Region and coordinates need their length below the line, the same for every photo.
    readonly property real lowestRule: footFigures - air - 360
    readonly property real footFigures: below ? 274 : page.height - (compact ? 92 : 107)
    readonly property real footRule: footFigures + air
    readonly property real sideTop: below ? 32 : rule + air
    // Where the map goes, and its point for the photo. Empty without a place or without room.
    readonly property rect mapArea: {
        if (!mapped || page.height > height && !below)
            return Qt.rect(0, 0, 0, 0);
        if (below) {
            const left = lone ? 0 : 256;
            return width - left < 200 ? Qt.rect(0, 0, 0, 0) : Qt.rect(left, 0, width - left, 230);
        }
        const top = rule + (lone ? 10 : compact ? 90 : 114);
        const bottom = page.height - (compact ? 149 : 160);
        return bottom - top < 160 ? Qt.rect(0, 0, 0, 0) : Qt.rect(0, top, width, bottom - top);
    }
    readonly property point spot: {
        if (below)
            return Qt.point(width - 150, 98);
        return Qt.point(Math.round(width * .425), Math.round(!compact && lone ? page.height / 2 : mapArea.y + mapArea.height * (compact ? .5 : .5463)));
    }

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
        return map?.isFor(seen.place, lone) ? state : "waiting";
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
            map?.show(seen.place, Qt.size(mapView.width, mapView.height), Qt.point(spot.x - mapView.x, spot.y - mapView.y), lone, Screen.devicePixelRatio);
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

    // The size at which a line fits, between the given ones.
    function fitting(metrics: FontMetrics, text: string, size: int, least: int, room: real): int {
        return Math.max(least, Math.min(size, Math.floor(room * metrics.font.pixelSize / Math.max(1, metrics.advanceWidth(text)))));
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
        id: strongMetrics
        font.family: fileText.face
        font.pixelSize: 100
        font.weight: Font.DemiBold
    }
    FontMetrics {
        id: thinMetrics
        font.family: fileText.thinFace
        font.pixelSize: 100
        font.weight: Font.Light
    }
    // At most three lines.
    TextMetrics {
        id: shortLens
        font: lensText.font
        text: info.lens
        elide: Text.ElideRight
        elideWidth: lensText.room * 2.6
    }
    TextMetrics {
        id: shortName
        font: fileText.font
        text: info.stem
        elide: Text.ElideRight
        elideWidth: page.width
    }

    // How many lines the file's name takes as a title, and what of it fits. Each line can lose a letter at its end.
    Text {
        id: wholeName
        visible: false
        width: nameText.width
        text: info.stem
        textFormat: Text.PlainText
        wrapMode: Text.Wrap
        font.family: nameText.thinFace
        font.pixelSize: nameText.font.pixelSize
        font.weight: Font.Light
        font.letterSpacing: nameText.font.letterSpacing
    }
    TextMetrics {
        id: titleName
        font: wholeName.font
        text: info.stem
        elide: Text.ElideRight
        elideWidth: nameText.lines * (nameText.width - wholeName.font.pixelSize)
    }

    // A click beside the photo closes the viewer, but not one on its details.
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
            // In a low window the region and the coordinates still need their length.
            height: info.below ? 340 : Math.max(scroll.height, 409, info.located ? info.upperRule + info.air + side.least + 92 : 0)

            PhotoButton {
                objectName: "infoClose"
                x: page.width - width + (info.below ? 2 : 10)
                y: info.closeTop - 10
                glyph: "close"
                glyphSize: 16
                hint: qsTr("Close")
                onClicked: info.closed()
            }

            // One beside its name and one large, so that each draws itself when the other fades.
            CameraDrawing {
                id: drawing
                objectName: "infoDrawing"
                y: (info.below ? 72.5 : info.compact ? 117 : 195) - height / 2
                width: Math.min(info.below ? 150 : info.compact ? 158 : 180, page.width * (info.compact ? .44 : .5))
                height: info.below ? 125 : info.compact ? 130 : 150
                art: info.large ? null : info.seen.camera
                animate: info.moves
            }
            CameraDrawing {
                objectName: "infoLargeDrawing"
                y: info.rule - (info.compact ? 110 : 120) - height
                width: page.width
                height: Math.min(270, info.rule - (info.compact ? 172 : 222))
                large: true
                art: info.large ? info.seen.camera : null
                animate: info.moves
            }

            Item {
                id: title
                readonly property bool aside: info.drawn && !info.large
                readonly property int textHeight: nameText.contentHeight + (lensText.words ? 6 + lensText.contentHeight : 0)
                x: aside ? drawing.width + (info.below ? 18 : info.compact ? 24 : 30) : 0
                y: {
                    if (info.large)
                        return info.rule - (info.compact ? 80 : 90);
                    if (info.centered && (!info.below || info.bare))
                        return info.rule - 22 - textHeight;
                    return drawing.y + (drawing.height - textHeight) / 2;
                }
                width: {
                    const room = (info.below && info.mapArea.width ? 318 : page.width - (info.below ? 32 : 0)) - x;
                    return aside ? Math.min(room, 150) : room;
                }

                PhotoText {
                    id: nameText
                    readonly property string thin: "font-family:'" + thinFace + "';font-weight:300"
                    readonly property int least: info.large ? 22 : 20
                    // A file name has the room between the close button and its date.
                    readonly property int lines: Math.max(1, Math.floor((info.rule - 22 - (lensText.words ? 6 + lensText.contentHeight : 0) - info.closeTop - 24) / spacing))
                    readonly property bool crowded: info.bare && wholeName.lineCount > lines
                    objectName: info.bare ? "infoName" : "infoCamera"
                    x: title.aside ? 0 : -2
                    // The letters stand in the middle of a line's room.
                    base: font.pixelSize + (spacing - font.pixelSize * 1.366) / 2
                    width: title.width - x
                    wrapMode: crowded ? TextEdit.WrapAnywhere : TextEdit.Wrap
                    font.pixelSize: {
                        if (title.aside)
                            return info.compact || info.below ? 20 : 24;
                        if (info.large)
                            return info.fitting(strongMetrics, info.heading.join(" "), 28, least, title.width);
                        const longest = info.bare ? info.stem : info.heading[info.heading[0].length > info.heading[1].length ? 0 : 1];
                        const long = longest.length;
                        const size = info.bare && long <= 20 ? 36 : long <= 13 ? 44 : long <= 16 ? 38 : long <= 26 ? 26 : 20;
                        const part = info.below && !info.bare ? .72 : info.below || info.compact ? .84 : 1;
                        return info.fitting(strongMetrics, longest, Math.round(size * part), least, title.width);
                    }
                    font.weight: info.drawn ? Font.DemiBold : Font.Medium
                    font.letterSpacing: -.2
                    spacing: Math.round(font.pixelSize * (info.drawn ? 1.22 : 1.12))
                    moves: info.moves
                    Accessible.name: info.bare ? info.fileName : words.replace("\n", " ")
                    parts: info.bare ? [
                        {
                            text: nameText.crowded ? titleName.elidedText : info.stem,
                            css: thin
                        }
                    ] : [
                        {
                            text: info.heading[0] + (info.heading[0] ? (info.large ? " " : "\n") : ""),
                            css: thin
                        },
                        {
                            text: info.heading[1]
                        }
                    ]
                    HoverHandler {
                        id: nameHover
                    }
                    WholeName {
                        visible: info.bare && nameHover.hovered
                    }
                }
                PhotoText {
                    id: lensText
                    readonly property string said: !info.bare ? shortLens.elidedText : info.values.TAKEN ?? (info.values.MODIFIED ? qsTr("Modified %1").arg(info.values.MODIFIED) : "")
                    readonly property real room: title.aside ? Math.min(title.width, info.compact || info.below ? 130 : 150) : title.width
                    objectName: info.bare ? "infoDate" : "infoLENS"
                    base: (nameText.words ? nameText.contentHeight + 6 : 0) + font.pixelSize + 1
                    width: info.balanced(said, room) + 1
                    wrapMode: TextEdit.Wrap
                    font.pixelSize: info.compact || info.below ? 12 : 13
                    font.weight: Font.Medium
                    spacing: info.compact || info.below ? 17 : 20
                    label: info.bare ? "" : "LENS"
                    moves: info.moves
                    parts: [
                        {
                            text: said,
                            alpha: .82
                        }
                    ]
                }
            }

            Rule {
                objectName: "infoRule"
                y: info.rule
                visible: !info.below && (info.bare || (info.titled || info.centered) && info.measured)
            }
            PhotoFigures {
                objectName: "infoSettings"
                names: info.bare ? ["PIXELS", "SIZE"] : ["SHUTTER", "APERTURE", "ISO"]
                values: info.figures
                moves: info.moves
                thin: true
                size: info.below ? 28 : info.compact ? 30 : 36
                smallSize: info.compact || info.below ? 17 : 20
                smallAlpha: .88
                letterSpacing: -.5
                column: info.bare ? (info.below ? 200 : page.width * 2 / 3) : info.below ? 84 : page.width / 3
                width: info.below && info.mapArea.width ? 250 : page.width - (info.located ? 20 : 0)
                height: page.height
                labelBase: info.rule + info.air + 7
                figureBase: info.rule + (info.below ? 57 : info.compact ? 58 : 70)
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
                west: info.below && !info.lone ? 113 : x - 13
                east: page.width - x - 14
                north: y - info.mapArea.y - (info.below ? 24 : info.compact ? 33 : info.lone ? 16 : 0)
                south: info.mapArea.y + info.mapArea.height - y - (info.below ? 7 : info.compact ? 1 : 2)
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
                y: info.footFigures + 3 - height
                width: 24
                height: (side.long + 6) * placeMap.opened
                clip: placeMap.opening
                Item {
                    id: side
                    readonly property real long: info.footFigures - info.sideTop
                    // The last letter's spacing stands outside.
                    readonly property real gpsLength: gpsText.implicitWidth - 1.5
                    readonly property real least: gpsLength + (regionText.words ? Math.min(regionText.implicitWidth, 220) + 48 : 0)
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
                        width: Math.min(implicitWidth, Math.max(0, side.long - side.gpsLength - 36))
                        clip: implicitWidth > width
                        parts: [
                            {
                                text: info.below ? "" : info.cut(info.seen.region, 60).toUpperCase(),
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

            PhotoFigures {
                objectName: "infoFile"
                visible: !info.bare
                names: ["TAKEN", "PIXELS", "SIZE"]
                values: info.bare ? {} : info.figures
                moves: info.moves
                size: 17
                smallSize: 12
                column: info.below ? Math.min(200, page.width * .3623) : page.width / 3
                width: page.width - (info.located ? 20 : 0)
                height: page.height
                labelBase: info.footFigures - (info.compact ? 26 : 25)
                figureBase: info.footFigures
            }
            Rule {
                objectName: "infoFootRule"
                y: info.footRule
                visible: !info.bare
            }
            PhotoText {
                id: fileText
                // Too small for the thin typeface below 20.
                readonly property int size: info.fitting(thinMetrics, info.stem, Math.min(info.compact || info.below ? 30 : 36, page.width / (Math.max(1, info.stem.length) * .62)), 18, page.width)
                objectName: info.bare ? "" : "infoName"
                visible: !info.bare && words !== ""
                x: -2
                // The capitals are .708 high.
                base: info.footRule + info.air + Math.ceil(size * .708)
                font.family: size < 20 ? face : thinFace
                font.weight: size < 20 ? Font.Normal : Font.Light
                font.letterSpacing: -.5
                font.pixelSize: size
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
        y: -implicitHeight - 6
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
