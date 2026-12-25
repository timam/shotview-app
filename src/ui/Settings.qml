pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls.Basic
import "formats.js" as Formats

// Preferences: the open photo dims and becomes the page. Every choice is a giant word on it, hollow
// until it is on. Five frames take the filmstrip's place, and open the groups of settings.
Popup {
    id: settings

    required property var session
    // Only macOS lets ShotView ask to become the default.
    required property var defaultViewer
    required property bool animate
    // The open photo, how far it is turned, and where it is.
    required property string picture
    required property int turn
    required property rect area
    // Where the page may start, and the middle of the row of frames.
    required property real top
    required property real row
    // A photo for each frame.
    required property var photos

    readonly property string typeface: Qt.platform.os === "osx" ? "Avenir Next" : "Segoe UI"

    // In the order of the frames. Every setting but the first and DESKTOP lists its choices.
    readonly property var all: [
        {
            name: qsTr("DEFAULT FOR")
        },
        {
            name: qsTr("START WITH"),
            key: "reopenLastFolder",
            words: [qsTr("OPENING SCREEN"), qsTr("LAST FOLDER")],
            values: [false, true]
        },
        {
            name: qsTr("SORTED BY"),
            key: "sortMode",
            words: [qsTr("NAME"), qsTr("NEWEST"), qsTr("OLDEST")],
            values: [0, 1, 2]
        },
        {
            name: qsTr("STACK"),
            key: "groupRaw",
            words: [qsTr("RAW + JPEG"), qsTr("OFF")],
            values: [true, false]
        },
        {
            name: qsTr("AT THE END"),
            key: "loop",
            words: [qsTr("STOP"), qsTr("START OVER")],
            values: [false, true]
        },
        {
            name: qsTr("SCROLLING"),
            key: "scrollChangesPhoto",
            words: [qsTr("ZOOMS"), qsTr("NEXT PHOTO")],
            values: [false, true]
        },
        {
            name: qsTr("TRASH"),
            key: "confirmTrash",
            words: [qsTr("ASK FIRST"), qsTr("RIGHT AWAY")],
            values: [true, false]
        },
        {
            name: qsTr("DESKTOP"),
            key: "dim"
        },
        {
            name: qsTr("CONTROLS HIDE AFTER"),
            key: "hideControlsAfter",
            values: [1, 2, 3, 5, 10]
        },
        {
            name: qsTr("FILMSTRIP"),
            key: "filmstripOnOpen",
            words: [qsTr("SHOWN"), qsTr("HIDDEN")],
            values: [true, false]
        },
        {
            name: qsTr("EACH SLIDE"),
            key: "interval"
        },
        {
            name: qsTr("SLIDES"),
            key: "shuffle",
            words: [qsTr("IN ORDER"), qsTr("SHUFFLED")],
            values: [false, true]
        }
    ]
    readonly property var groups: [
        {
            name: qsTr("DEFAULT FOR"),
            from: 0,
            to: 0
        },
        {
            name: qsTr("START WITH"),
            from: 1,
            to: 1
        },
        {
            name: qsTr("BROWSING"),
            from: 2,
            to: 6
        },
        {
            name: qsTr("VIEWING"),
            from: 7,
            to: 9
        },
        {
            name: qsTr("SLIDESHOW"),
            from: 10,
            to: 11
        }
    ].slice(first)
    readonly property int first: defaultViewer ? 0 : 1

    // The open setting, and the one last open in each group.
    property int at: first
    property var visited: ({})
    readonly property var current: all[at]
    readonly property int group: groups.findIndex(group => at <= group.to)
    readonly property bool named: groups[group].to > groups[group].from
    readonly property bool formats: at === 0
    readonly property bool numbers: current.key === "interval" || current.key === "hideControlsAfter"

    // The letter whose formats show, or what was typed.
    property string find
    // As text, because a list counts as changed even when it holds the same formats.
    readonly property string available: [...(defaultViewer?.formats ?? []), ...(defaultViewer?.defaults ?? [])].sort().join("|")
    readonly property string letters: Array.from("ABCDEFGHIJKLMNOPQRSTUVWXYZ").filter(letter => Formats.find(letter, available.split("|")).length).join("|")
    // The format macOS is asking about. Nothing else can change until it answers.
    property string asked
    readonly property bool asking: !!defaultViewer?.busy

    readonly property string listing: {
        if (!current.key)
            return Formats.find(find, available.split("|")).join("|");
        if (current.key === "dim")
            return qsTr("DARK");
        if (current.key === "interval")
            return seconds(session.interval, page.width < 600 || session.interval >= 90 ? 3 : 5).join("|");
        // Long choices take two lines on a tall photo.
        const tall = page.width < 600 && page.height > 600;
        return current.words?.map(word => tall ? word.replace(" ", "\n") : word).join("|") ?? current.values.join("|");
    }
    readonly property var choices: listing ? listing.split("|") : []
    readonly property string unit: current.key === "dim" ? session.dim + "%" : numbers ? qsTr("SECONDS") : current.key === "confirmTrash" && session.confirmTrash ? qsTr("HOLD") : ""

    readonly property var steps: [1, 2, 3, 4, 5, 6, 8, 10, 15, 20, 30, 45, 60, 90, 120, 300, 600, 1200, 1800, 3600]

    // The steps on both sides of a time, which may be between two of them.
    function seconds(now: int, count: int): var {
        const times = steps.includes(now) ? steps : [...steps, now].sort((a, b) => a - b);
        const from = Math.max(0, Math.min(times.length - count, times.indexOf(now) - (count >> 1)));
        return times.slice(from, from + count);
    }

    function go(to: int) {
        if (asking || to === at || to < first || to >= all.length)
            return;
        at = to;
        visited[groups[group].name] = to;
        page.recover();
    }

    function openGroup(index: int) {
        go(visited[groups[index].name] ?? groups[index].from);
    }

    function show(text: string) {
        if (asking || !text)
            return;
        find = text;
        page.recover();
    }

    // Opens on the format of the open photo.
    function showOpenPhoto() {
        const format = session.fileName.split(".").pop().toUpperCase().replace(/^HDR$/, "PIC");
        const known = letters.split("|");
        find = [format.charAt(0), "J"].find(letter => letter && known.includes(letter)) ?? known[0];
    }

    function isOn(index: int): bool {
        if (formats)
            return (defaultViewer?.defaults ?? []).includes(choices[index]);
        return session[current.key] === (current.values?.[index] ?? Number(choices[index]));
    }

    function choose(index: int) {
        if (asking || index >= choices.length)
            return;
        if (!formats) {
            session[current.key] = current.values?.[index] ?? Number(choices[index]);
            return;
        }
        asked = choices[index];
        if (isOn(index))
            defaultViewer.giveBack(asked);
        else
            defaultViewer.makeDefault(asked);
    }

    function nudge(by: int) {
        const times = seconds(session.interval, steps.length + 1);
        session.interval = times[Math.max(0, Math.min(times.length - 1, times.indexOf(session.interval) + by))];
    }

    objectName: "settings"
    width: parent.width
    height: parent.height
    padding: 0
    modal: true
    focus: true
    closePolicy: Popup.CloseOnEscape
    background: null
    Overlay.modal: Item {}
    onAboutToShow: {
        defaultViewer?.refresh();
        showOpenPhoto();
        page.last = null;
        if (animate)
            gather.restart();
    }
    onOpened: page.forceActiveFocus()

    enter: Transition {
        enabled: settings.animate
        NumberAnimation {
            property: "opacity"
            from: 0
            to: 1
            duration: 300
        }
    }
    exit: Transition {
        enabled: settings.animate
        NumberAnimation {
            property: "opacity"
            to: 0
            duration: 200
        }
    }

    component Label: Text {
        color: "white"
        font.family: settings.typeface
        font.pixelSize: page.large ? 15 : 12
        font.weight: Font.DemiBold
        font.letterSpacing: 2.5
    }

    // Opens what the pointer rests on. A pointer on its way elsewhere passes over, and something
    // that appears under a still pointer stays closed.
    component Rest: HoverHandler {
        id: rest
        property int delay: 90
        readonly property point place: point.scenePosition
        readonly property Timer timer: Timer {
            interval: rest.delay
            onTriggered: rest.rested()
        }

        signal rested

        cursorShape: Qt.PointingHandCursor
        onPlaceChanged: {
            if (hovered && page.moved(place))
                timer.restart();
        }
        onHoveredChanged: {
            if (!hovered)
                timer.stop();
        }
    }

    contentItem: Item {
        // Outside the page and the frames.
        MouseArea {
            anchors.fill: parent
            onClicked: settings.close()
        }

        Rectangle {
            id: veil
            readonly property real farX: Math.max(settings.area.x + settings.area.width, page.x + page.width)
            readonly property real farY: Math.max(settings.area.y + settings.area.height, page.y + page.height)
            // The page outgrows a small photo, so the photo grows with it.
            readonly property bool outgrown: width > settings.area.width + 2 || height > settings.area.height + 2
            x: Math.round(Math.min(settings.area.x, page.x))
            y: Math.round(Math.min(settings.area.y, page.y))
            width: Math.round(farX) - x
            height: Math.round(farY) - y
            color: outgrown ? "#0d0e13" : "transparent"
            clip: true

            Image {
                readonly property bool turned: settings.turn % 180 !== 0
                anchors.centerIn: parent
                width: turned ? parent.height : parent.width
                height: turned ? parent.width : parent.height
                rotation: settings.turn
                source: settings.visible && veil.outgrown ? settings.picture : ""
                fillMode: Image.PreserveAspectCrop
                asynchronous: true
                cache: false
            }
            // Dark enough for white words over any photo.
            Rectangle {
                anchors.fill: parent
                color: "#a3090a0d"
                border.color: "#4dffffff"
            }
            MouseArea {
                anchors.fill: parent
            }
        }

        // The part of the photo above the frames.
        FocusScope {
            id: page
            objectName: "settingsPage"

            readonly property real floor: Math.min(settings.row, parent.height - 40) - 37
            readonly property real start: Math.max(settings.top, settings.area.y)
            readonly property real end: Math.min(floor, settings.area.y + settings.area.height)

            readonly property bool large: width > 700 && height > 500
            readonly property bool high: height > 500
            readonly property int margin: Math.round(Math.max(26, Math.min(64, width * .06)))
            readonly property int foot: high ? margin : 14
            // Letters or names stand on one line, or two, above the choices.
            readonly property int lineHeight: large ? 52 : high ? 42 : 30
            readonly property int count: settings.letters.split("|").length
            readonly property int lines: settings.formats && (width - 2 * margin) / count < 24 ? 2 : 1
            readonly property int perLine: Math.ceil(count / lines)
            readonly property real cell: (width - 2 * margin) / Math.max(perLine, 12)
            readonly property int choicesTop: height - foot - Math.round(height * .41)
            readonly property real headingsTop: choicesTop - (high ? 18 : 10) - (width - 2 * margin < 24 * count ? 2 : 1) * lineHeight
            readonly property real headingSize: settings.formats ? Math.min(cell * .72, lineHeight * .74) : large ? 21 : high ? 15 : 13
            readonly property var headings: settings.formats ? placeLetters() : settings.named ? placeNames() : []
            readonly property var layout: arrange()

            property var last: null
            property string typed
            property real typedAt: 0
            property real wheeledAt: 0

            function moved(to: point): bool {
                const before = last;
                last = to;
                return !!before && Math.hypot(to.x - before.x, to.y - before.y) > 2;
            }

            // Keeps the keyboard here when the choice that had it goes away.
            function recover() {
                if (answers.activeFocus)
                    forceActiveFocus();
            }

            // In ems.
            function wide(text: string): real {
                return Math.max(...text.split("\n").map(line => ruler.advanceWidth(line))) / ruler.font.pixelSize;
            }

            function placeLetters(): var {
                const first = margin - (cell - wide("A") * headingSize) / 2;
                return settings.letters.split("|").map((letter, i) => ({
                            x: first + i % perLine * cell,
                            y: headingsTop + Math.floor(i / perLine) * lineHeight,
                            width: cell,
                            ink: wide(letter) * headingSize
                        }));
            }

            function placeNames(): var {
                const space = headingSize * 1.9;
                const group = settings.groups[settings.group];
                let x = 0;
                let line = 0;
                return settings.all.slice(group.from, group.to + 1).map(setting => {
                    const ink = wide(setting.name) * headingSize + setting.name.length * .6;
                    if (x && x + ink > width - 2 * margin) {
                        x = 0;
                        ++line;
                    }
                    const place = {
                        x: margin + x - space / 2,
                        y: headingsTop + line * lineHeight,
                        width: ink + space,
                        ink: ink
                    };
                    x += ink + space;
                    return place;
                });
            }

            // Makes the choices as big as they fit, and says where each one goes.
            function arrange(): var {
                const words = settings.choices;
                if (!words.length)
                    return {
                        size: 0,
                        places: [],
                        top: choicesTop,
                        foot: choicesTop,
                        end: margin
                    };
                const {
                    formats,
                    named,
                    numbers
                } = settings;
                const under = width < 700 && settings.unit !== "";
                const unitWidth = !settings.unit || under ? 0 : 12 * Math.max(4, settings.unit.length) + 18;
                const top = named && headings.length ? headings[headings.length - 1].y + lineHeight + (large ? 24 : 15) : choicesTop;
                const bottom = height - foot - (under ? 26 : 0);
                const room = named || formats ? bottom - top : bottom - (height > 400 ? 110 : 84);
                const tag = formats ? (large ? 30 : 20) : 0;
                const lead = formats ? 1 : .9;
                const gap = numbers ? .38 : .42;
                const deep = words.map(word => word.split("\n").length);
                const tall = Math.max(...deep) > 1;

                const fit = columns => {
                    const rows = tall ? deep.reduce((a, b) => a + b, 0) + .22 * (deep.length - 1) : Math.ceil(words.length / columns);
                    const widths = Array.from({
                        length: columns
                    }, (_, column) => Math.max(...words.filter((_, i) => i % columns === column).map(word => Math.max(wide(word), Formats.maker(word) ? 1.6 : 0))));
                    const ems = widths.reduce((a, b) => a + b, 0) + gap * (columns - 1);
                    const most = !large ? 150 : rows === 1 ? 250 : 158;
                    return {
                        rows,
                        widths,
                        size: Math.max(12, Math.floor(Math.min(most, (width - 2 * margin - unitWidth) / ems, (room - rows * tag) / (rows * lead))))
                    };
                };
                // Formats take as few rows as keep them nearly as big as they can be.
                const tries = (formats ? [4, 3, 2, 1].filter(columns => columns <= words.length) : [numbers ? words.length : 1]).map(fit);
                const best = Math.max(...tries.map(attempt => attempt.size));
                const {
                    rows,
                    widths,
                    size
                } = tries.filter(attempt => attempt.size >= best * .8).pop();
                const columns = widths.length;

                const line = Math.round(size * lead);
                const step = line + tag;
                // From the top of a line to the top of its capitals.
                const rise = line / 2 - size * capitals / 2;
                const firstY = named ? top - rise : formats ? top + tag - size * .1 : bottom - rows * step + size * .09;
                const columnX = widths.map((_, i) => margin - size * .07 + size * (widths.slice(0, i).reduce((a, b) => a + b, 0) + gap * i));
                const places = words.map((word, i) => ({
                            x: columnX[i % columns],
                            y: Math.round(firstY + (tall ? line * deep.slice(0, i).reduce((a, b) => a + b + .22, 0) : step * Math.floor(i / columns))),
                            width: wide(word) * size,
                            height: line * deep[i],
                            maker: i % columns === 0 || Formats.maker(words[i - 1]) !== Formats.maker(word) ? Formats.maker(word) : ""
                        }));
                const ending = places[places.length - 1];
                return {
                    size,
                    places,
                    line,
                    rise,
                    tag,
                    under,
                    top: places[0].y + rise,
                    foot: ending.y + ending.height - rise,
                    end: ending.x + ending.width
                };
            }

            // The height of a capital, in ems, in both typefaces.
            readonly property real capitals: .708

            x: Math.round(Math.max(20, Math.min(parent.width - width - 20, settings.area.x + (settings.area.width - width) / 2)))
            y: Math.round(Math.max(settings.top, Math.min(floor - height, (start + end - height) / 2)))
            width: Math.round(Math.max(Math.min(settings.area.width, parent.width), Math.min(440, parent.width - 40)))
            height: Math.round(Math.max(end - start, Math.min(320, floor - settings.top)))

            Keys.onPressed: event => {
                const key = event.key;
                if (event.modifiers & (Qt.ControlModifier | Qt.MetaModifier | Qt.AltModifier)) {
                    if (key === Qt.Key_Comma && event.modifiers === Qt.ControlModifier)
                        settings.close();
                    return;
                }
                const focused = answers.focusedIndex();
                if (key === Qt.Key_Left || key === Qt.Key_Right) {
                    const by = key === Qt.Key_Right ? 1 : -1;
                    const all = settings.letters.split("|");
                    const next = all.indexOf(settings.find.charAt(0)) + by;
                    if (!settings.formats || next >= all.length)
                        settings.go(settings.at + by);
                    else if (next >= 0)
                        settings.show(all[next]);
                    forceActiveFocus();
                } else if (key === Qt.Key_Up || key === Qt.Key_Down) {
                    answers.focusOn(focused + (key === Qt.Key_Down ? 1 : -1));
                } else if ((key === Qt.Key_Return || key === Qt.Key_Enter) && focused < 0 && settings.formats && settings.choices.length === 1) {
                    settings.choose(0);
                } else if (key === Qt.Key_Backspace && settings.formats) {
                    settings.show(settings.find.slice(0, -1));
                } else if (!type(event.text.toUpperCase())) {
                    return;
                }
                event.accepted = true;
            }

            // A time in seconds, or the start of a format or a camera maker.
            function type(text: string): bool {
                const pause = Date.now() - typedAt;
                if (settings.current.key === "interval" && /^\d$/.test(text)) {
                    typed = ((pause < 900 ? typed : "") + text).slice(-4);
                    settings.session.interval = Math.max(1, Math.min(3600, Number(typed)));
                } else if (settings.formats && /^[A-Z0-9 ]$/.test(text)) {
                    const known = settings.available.split("|");
                    const found = [pause < 2000 ? settings.find + text : text, text].find(text => text.trim() && Formats.find(text, known).length);
                    if (!found)
                        return false;
                    settings.show(found);
                } else {
                    return false;
                }
                typedAt = Date.now();
                return true;
            }

            FontMetrics {
                id: ruler
                font: Qt.font({
                    family: settings.typeface,
                    pixelSize: 100,
                    weight: Font.Bold
                })
            }

            WheelHandler {
                enabled: settings.current.key === "interval"
                acceptedDevices: PointerDevice.Mouse | PointerDevice.TouchPad
                onWheel: event => {
                    const amount = event.pixelDelta.y || event.angleDelta.y;
                    if (Math.abs(amount) < 4 || Date.now() - page.wheeledAt < 90)
                        return;
                    page.wheeledAt = Date.now();
                    settings.nudge(amount < 0 ? 1 : -1);
                }
            }

            Repeater {
                // As text for the same reason as the formats.
                readonly property string names: settings.formats ? settings.letters : settings.named ? settings.all.slice(settings.groups[settings.group].from, settings.groups[settings.group].to + 1).map(setting => setting.name).join("|") : ""
                model: names ? names.split("|") : []
                delegate: AbstractButton {
                    id: heading
                    required property int index
                    required property string modelData
                    readonly property var place: page.headings[index] ?? ({})
                    readonly property int setting: settings.groups[settings.group].from + index
                    readonly property bool open: settings.formats ? settings.find.startsWith(modelData) : settings.at === setting
                    function visit() {
                        if (settings.formats)
                            settings.show(modelData);
                        else
                            settings.go(setting);
                    }
                    objectName: "heading" + modelData
                    x: place.x ?? 0
                    y: place.y ?? 0
                    width: place.width ?? 0
                    height: page.lineHeight
                    focusPolicy: Qt.NoFocus
                    text: modelData
                    Accessible.role: Accessible.PageTab
                    Accessible.selected: open
                    onClicked: visit()
                    contentItem: Item {
                        Text {
                            id: title
                            anchors.centerIn: parent
                            text: heading.text
                            color: "white"
                            font.family: settings.typeface
                            font.pixelSize: page.headingSize
                            font.weight: Font.Bold
                            font.letterSpacing: settings.formats ? 0 : .6
                        }
                        Rectangle {
                            x: title.x
                            y: Math.round(parent.height / 2 + page.headingSize * .36 + (page.large ? 9 : 5))
                            width: heading.place.ink ?? 0
                            height: 2
                            opacity: heading.open ? 1 : over.hovered && !settings.asking ? .55 : 0
                            Behavior on opacity {
                                enabled: settings.animate
                                NumberAnimation {
                                    duration: 150
                                }
                            }
                        }
                    }
                    Rest {
                        id: over
                        onRested: {
                            if (!heading.open)
                                heading.visit();
                        }
                    }
                }
            }

            Label {
                objectName: "settingsLabel"
                visible: !settings.named
                x: page.margin
                y: (settings.formats ? page.headingsTop + (page.large ? 16 : 10) : page.layout.top) - (page.large ? 50 : 38)
                height: 20
                verticalAlignment: Text.AlignVCenter
                text: settings.current.name + (settings.formats && settings.find.length > 1 ? "  " + settings.find : "")
                Accessible.role: Accessible.Heading
            }
            Label {
                visible: settings.formats && !settings.choices.length
                x: page.margin
                y: page.choicesTop
                width: page.width - 2 * page.margin
                wrapMode: Text.WordWrap
                font.letterSpacing: .3
                text: settings.defaultViewer?.status ?? ""
            }

            FocusScope {
                id: answers

                // The words rise into place whenever others take over.
                readonly property string screen: settings.at + settings.find
                property real sunk: 0

                function focusedIndex(): int {
                    if (dark.activeFocus)
                        return 0;
                    for (let i = 0; i < words.count; ++i) {
                        if (words.itemAt(i)?.activeFocus)
                            return i;
                    }
                    return -1;
                }
                function focusOn(index: int) {
                    const count = settings.choices.length;
                    if (index < 0)
                        page.forceActiveFocus();
                    else if (dark.visible)
                        dark.forceActiveFocus(Qt.TabFocusReason);
                    else
                        words.itemAt(Math.min(index, count - 1))?.forceActiveFocus(Qt.TabFocusReason);
                }

                width: parent.width
                height: parent.height
                opacity: 1 - sunk
                transform: Translate {
                    y: 18 * answers.sunk
                }
                onScreenChanged: {
                    if (settings.animate && settings.visible)
                        rising.restart();
                }
                NumberAnimation on sunk {
                    id: rising
                    running: false
                    from: 1
                    to: 0
                    duration: 340
                    easing.type: Easing.OutQuint
                }

                Repeater {
                    id: words
                    model: settings.current.key === "dim" ? [] : settings.choices
                    delegate: AbstractButton {
                        id: choice
                        required property int index
                        required property string modelData
                        readonly property var place: page.layout.places[index] ?? ({})
                        readonly property bool on: settings.isOn(index)
                        readonly property bool waiting: settings.asking && settings.formats && settings.asked === modelData
                        // Trash without a question takes a longer press.
                        readonly property bool guarded: settings.current.key === "confirmTrash" && index === 1 && !on
                        readonly property bool holding: guarded && down

                        objectName: "choice" + index
                        x: place.x ?? 0
                        y: place.y ?? 0
                        width: place.width ?? 0
                        height: place.height ?? 0
                        focusPolicy: Qt.TabFocus
                        text: modelData.replace("\n", " ")
                        Accessible.role: settings.formats ? Accessible.CheckBox : Accessible.RadioButton
                        Accessible.checkable: true
                        Accessible.checked: on
                        Accessible.name: (Formats.maker(modelData) + " " + text + (guarded ? qsTr(", hold to choose") : "")).trim()
                        Accessible.description: settings.formats ? settings.defaultViewer?.status ?? "" : ""
                        Accessible.onPressAction: settings.choose(index)
                        onClicked: {
                            if (!guarded)
                                settings.choose(index);
                        }
                        Keys.onReturnPressed: event => {
                            if (!event.isAutoRepeat)
                                click();
                        }
                        Keys.onEnterPressed: click()
                        Timer {
                            running: choice.holding
                            interval: 900
                            onTriggered: settings.choose(choice.index)
                        }
                        background: Rectangle {
                            visible: choice.visualFocus
                            anchors.fill: parent
                            anchors.margins: -5
                            color: "transparent"
                            border.color: "white"
                            border.width: 2
                        }
                        contentItem: Item {
                            LightWord {
                                y: page.layout.rise ?? 0
                                text: choice.modelData
                                face: ruler.font
                                size: page.layout.size
                                lineHeight: page.layout.line ?? 0
                                lit: hover.hovered && !settings.asking
                                fill: choice.waiting ? .5 : choice.on || choice.holding ? 1 : 0
                                Behavior on fill {
                                    enabled: settings.animate
                                    NumberAnimation {
                                        duration: choice.holding ? 900 : 280
                                        easing.type: choice.holding ? Easing.Linear : Easing.OutCubic
                                    }
                                }
                                SequentialAnimation on opacity {
                                    running: choice.waiting && settings.animate
                                    loops: Animation.Infinite
                                    alwaysRunToEnd: true
                                    NumberAnimation {
                                        to: .55
                                        duration: 800
                                        easing.type: Easing.InOutSine
                                    }
                                    NumberAnimation {
                                        to: 1
                                        duration: 800
                                        easing.type: Easing.InOutSine
                                    }
                                }
                            }
                            Label {
                                x: page.layout.size * .07
                                y: (page.layout.rise ?? 0) - (page.large ? 29 : 23)
                                text: choice.place.maker ?? ""
                                font.pixelSize: 11
                                font.letterSpacing: 1.5
                            }
                            // Digits can be typed here.
                            Rectangle {
                                visible: settings.current.key === "interval" && choice.on
                                x: parent.width + page.layout.size * .03
                                y: page.layout.rise ?? 0
                                width: 2
                                height: page.layout.size * page.capitals
                                SequentialAnimation on opacity {
                                    running: settings.visible && settings.animate && settings.current.key === "interval"
                                    loops: Animation.Infinite
                                    PropertyAction {
                                        value: 1
                                    }
                                    PauseAnimation {
                                        duration: 550
                                    }
                                    PropertyAction {
                                        value: 0
                                    }
                                    PauseAnimation {
                                        duration: 550
                                    }
                                }
                            }
                        }
                        HoverHandler {
                            id: hover
                            cursorShape: Qt.PointingHandCursor
                        }
                    }
                }

                // The word fills as far as the desktop is dark. The page stays put, so the desktop shows it.
                Slider {
                    id: dark
                    objectName: "settingsDim"
                    readonly property var place: page.layout.places[0] ?? ({})
                    readonly property int beyond: page.large ? 18 : 12
                    visible: settings.current.key === "dim"
                    x: (place.x ?? 0) + page.layout.size * .07
                    y: page.layout.top - beyond
                    width: Math.max(1, (place.width ?? 0) - page.layout.size * .14)
                    height: page.layout.size * page.capitals + 2 * beyond
                    padding: 0
                    from: 0
                    to: 100
                    stepSize: 1
                    snapMode: Slider.SnapAlways
                    focusPolicy: Qt.TabFocus
                    value: settings.session.dim
                    Accessible.name: qsTr("DESKTOP") + ", " + settings.unit
                    onMoved: settings.session.dim = Math.round(value)
                    background: Item {
                        LightWord {
                            x: -page.layout.size * .07
                            y: dark.beyond
                            text: settings.listing
                            face: ruler.font
                            size: page.layout.size
                            fill: (dark.position * dark.width - x) / (dark.place.width || 1)
                            visible: dark.visible
                        }
                        Rectangle {
                            visible: dark.visualFocus
                            anchors.fill: parent
                            anchors.margins: -6
                            color: "transparent"
                            border.color: "white"
                            border.width: 2
                        }
                    }
                    handle: Rectangle {
                        x: dark.position * (dark.width - width)
                        width: 2
                        height: dark.height
                    }
                    HoverHandler {
                        cursorShape: Qt.SizeHorCursor
                    }
                }

                Label {
                    objectName: "settingsUnit"
                    x: page.layout.under ? page.margin : page.layout.end + 16
                    y: page.layout.under ? page.layout.foot + 12 : page.layout.foot - 18
                    height: 20
                    verticalAlignment: Text.AlignVCenter
                    text: settings.unit
                }
            }

            AbstractButton {
                id: closer
                objectName: "settingsClose"
                anchors.right: parent.right
                anchors.top: parent.top
                anchors.margins: 10
                width: 44
                height: 44
                focusPolicy: Qt.TabFocus
                Accessible.name: qsTr("Close Preferences")
                onClicked: settings.close()
                background: Rectangle {
                    color: closing.hovered ? "#24ffffff" : "transparent"
                    border.color: closer.visualFocus ? "white" : "transparent"
                }
                contentItem: Item {
                    Image {
                        anchors.centerIn: parent
                        source: "icons/close-outline.svg"
                        sourceSize: Qt.size(18, 18)
                    }
                }
                HoverHandler {
                    id: closing
                    cursorShape: Qt.PointingHandCursor
                }
            }
        }

        // The filmstrip's photos gather into one frame per group.
        Item {
            id: frames
            readonly property int count: settings.groups.length
            readonly property int frameWidth: Math.min(168, Math.floor((width - 24 - 8 * (count - 1)) / count))
            property real gathered: 1

            width: parent.width
            height: 50
            y: Math.round(page.floor + 12)

            NumberAnimation on gathered {
                id: gather
                running: false
                from: 0
                to: 1
                duration: 450
                easing.type: Easing.OutQuint
            }
            // Between two frames there is nothing to close.
            MouseArea {
                anchors.centerIn: parent
                width: frames.count * (frames.frameWidth + 8)
                height: parent.height
            }
            Repeater {
                model: settings.groups.map(group => group.name)
                delegate: AbstractButton {
                    id: frame
                    required property int index
                    required property string modelData
                    readonly property bool open: index === settings.group
                    readonly property real middle: frames.width / 2 + (index - (frames.count - 1) / 2) * (frames.frameWidth + 8)
                    readonly property real origin: frames.width / 2 + (index - (frames.count - 1) / 2) * 120
                    property int growth: open ? 6 : 0
                    objectName: "frame" + index
                    width: 48 + (frames.frameWidth - 48) * frames.gathered + growth
                    height: 32 + 12 * frames.gathered + growth
                    x: Math.round(origin + (middle - origin) * frames.gathered - width / 2)
                    y: Math.round((frames.height - height) / 2)
                    z: open ? 1 : 0
                    focusPolicy: Qt.TabFocus
                    text: modelData
                    Accessible.role: Accessible.PageTab
                    Accessible.selected: open
                    onClicked: settings.openGroup(index)
                    onVisualFocusChanged: {
                        if (visualFocus && !open)
                            settings.openGroup(index);
                    }
                    // The page answers the arrow keys wherever the keyboard is.
                    Keys.forwardTo: page
                    Behavior on growth {
                        enabled: settings.animate
                        NumberAnimation {
                            duration: 200
                            easing.type: Easing.OutCubic
                        }
                    }
                    contentItem: Item {
                        clip: true
                        Image {
                            anchors.fill: parent
                            source: settings.visible ? settings.photos[frame.index + settings.first] ?? "" : ""
                            // Small enough to blur when it is stretched.
                            sourceSize: Qt.size(64, 24)
                            fillMode: Image.PreserveAspectCrop
                            asynchronous: true
                        }
                        Rectangle {
                            anchors.fill: parent
                            color: resting.hovered ? "#8f090a0d" : "#a8090a0d"
                            border.color: frame.open ? "white" : "#38ffffff"
                            border.width: frame.open || frame.visualFocus ? 2 : 1
                        }
                        Label {
                            anchors.fill: parent
                            anchors.margins: 2
                            opacity: frames.gathered
                            horizontalAlignment: Text.AlignHCenter
                            verticalAlignment: Text.AlignVCenter
                            wrapMode: Text.WordWrap
                            text: frame.text
                            font.pixelSize: frames.frameWidth > 116 ? 12 : 10
                            font.letterSpacing: frames.frameWidth > 116 ? 1.2 : .4
                        }
                    }
                    Rest {
                        id: resting
                        delay: 110
                        onRested: {
                            if (!frame.open)
                                settings.openGroup(frame.index);
                        }
                    }
                }
            }
        }
    }
}
