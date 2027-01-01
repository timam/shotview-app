pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls.Basic
import "formats.js" as Formats

// Preferences: the open photo dims and becomes the page. Every choice is a giant word on it, hollow
// until it is on. A row of frames takes the filmstrip's place, and opens the groups of settings.
Popup {
    id: settings

    required property var session
    // Only macOS lets ShotView ask to become the default.
    required property var defaultViewer
    required property bool animate
    // The open photo, how far it is turned, where it is, and where all of it is when zoomed in.
    required property string picture
    required property int turn
    required property rect area
    required property rect whole
    // Where the page may start, and the middle of the row of frames.
    required property real top
    required property real row
    // A photo for each frame.
    required property var photos

    readonly property string typeface: Qt.platform.os === "osx" ? "Avenir Next" : "Segoe UI"

    // In the order of the frames. Every setting but the first, DESKTOP and the last two lists its choices.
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
            name: qsTr("MAPS"),
            key: "maps",
            words: [qsTr("SHOW"), qsTr("HIDE")],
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
        },
        {
            name: qsTr("SHORTCUTS")
        },
        {
            name: qsTr("ABOUT")
        }
    ]
    readonly property var groups: [
        {
            name: qsTr("DEFAULT FOR"),
            from: 0,
            to: 0
        },
        {
            name: qsTr("BROWSING"),
            from: 1,
            to: 6
        },
        {
            name: qsTr("VIEWING"),
            from: 7,
            to: 10
        },
        {
            name: qsTr("SLIDESHOW"),
            from: 11,
            to: 12
        },
        {
            name: qsTr("SHORTCUTS"),
            from: 13,
            to: 13
        },
        {
            name: qsTr("ABOUT"),
            from: 14,
            to: 14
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
    readonly property bool shortcuts: at === all.length - 2
    readonly property bool about: at === all.length - 1
    readonly property bool numbers: current.key === "interval" || current.key === "hideControlsAfter"

    // The start of a format or a camera maker, as typed.
    property string find
    // The format macOS is asking about. Nothing else can change until it answers.
    property string asked
    readonly property bool asking: !!defaultViewer?.busy

    readonly property string listing: {
        if (about)
            return "SHOTVIEW";
        if (!current.key)
            return "";
        if (current.key === "dim")
            return qsTr("DARK");
        if (current.key === "interval")
            return seconds(session.interval, page.width < 600 || session.interval >= 90 ? 3 : 5).join("|");
        // Long choices take two lines on a tall photo.
        const tall = page.width < 600 && page.height > 600;
        return current.words?.map(word => tall ? word.replace(" ", "\n") : word).join("|") ?? current.values.join("|");
    }
    readonly property var choices: listing ? listing.split("|") : []
    readonly property string unit: current.key === "dim" ? session.dim + "%" : numbers ? qsTr("SECONDS") : ""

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
        find = "";
        page.recover();
        if (formats)
            panes.close();
    }

    function openGroup(index: int) {
        go(visited[groups[index].name] ?? groups[index].from);
    }

    function isOn(index: int): bool {
        return session[current.key] === (current.values?.[index] ?? Number(choices[index]));
    }

    function choose(index: int) {
        if (index < choices.length)
            session[current.key] = current.values?.[index] ?? Number(choices[index]);
    }

    // Makes ShotView the default for a format, or gives it back to Preview.
    function toggle(format: string) {
        if (asking)
            return;
        find = "";
        asked = format;
        if ((defaultViewer?.defaults ?? []).includes(format))
            defaultViewer.giveBack(format);
        else
            defaultViewer.makeDefault(format);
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
        find = "";
        page.last = null;
        if (formats)
            panes.close();
        if (animate)
            gather.restart();
    }
    onOpened: {
        answers.focus = false;
        page.forceActiveFocus();
    }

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
                color: settings.formats || settings.shortcuts ? "#db090a0d" : "#a3090a0d"
                border.color: "#4dffffff"
                Behavior on color {
                    enabled: settings.animate
                    ColorAnimation {
                        duration: 200
                    }
                }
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
            // Names stand on one line, or two, above the choices.
            readonly property int lineHeight: large ? 52 : high ? 42 : 30
            readonly property int choicesTop: height - foot - Math.round(height * .41)
            readonly property real headingsTop: choicesTop - (high ? 18 : 10) - lineHeight
            readonly property real headingSize: large ? 21 : high ? 15 : 13
            readonly property var headings: settings.named ? placeNames() : []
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
                const lost = answers.activeFocus || panes.activeFocus;
                // A hidden link would get it back from the page.
                answers.focus = false;
                if (lost)
                    forceActiveFocus();
            }

            // In ems.
            function wide(text: string): real {
                return Math.max(...text.split("\n").map(line => ruler.advanceWidth(line))) / ruler.font.pixelSize;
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
                    named,
                    numbers
                } = settings;
                const under = width < 700 && settings.unit !== "";
                const unitWidth = !settings.unit || under ? 0 : 12 * Math.max(4, settings.unit.length) + 18;
                const top = named && headings.length ? headings[headings.length - 1].y + lineHeight + (large ? 24 : 15) : choicesTop;
                const bottom = height - foot - (settings.about ? credits.height + (large ? 63 : high ? 36 : 10) : under ? 26 : 0);
                const room = named ? bottom - top : bottom - lineHeight - 24;
                const lead = .9;
                const gap = numbers ? .38 : .42;
                const deep = words.map(word => word.split("\n").length);
                const tall = Math.max(...deep) > 1;

                const columns = numbers ? words.length : 1;
                const rows = tall ? deep.reduce((a, b) => a + b, 0) + .22 * (deep.length - 1) : Math.ceil(words.length / columns);
                const widths = numbers ? words.map(wide) : [Math.max(...words.map(wide))];
                const ems = widths.reduce((a, b) => a + b, 0) + gap * (columns - 1);
                const most = !large ? 150 : rows === 1 && named ? 250 : 158;
                const size = Math.max(12, Math.floor(Math.min(most, (width - 2 * margin - unitWidth) / ems, room / (rows * lead))));

                const line = Math.round(size * lead);
                // From the top of a line to the top of its capitals.
                const rise = line / 2 - size * capitals / 2;
                const firstY = named ? top - rise : bottom - rows * line + size * .09;
                const columnX = widths.map((_, i) => margin - size * .07 + size * (widths.slice(0, i).reduce((a, b) => a + b, 0) + gap * i));
                const places = words.map((word, i) => ({
                            x: columnX[i % columns],
                            y: Math.round(firstY + (tall ? line * deep.slice(0, i).reduce((a, b) => a + b + .22, 0) : line * Math.floor(i / columns))),
                            width: wide(word) * size,
                            height: line * deep[i]
                        }));
                const ending = places[places.length - 1];
                return {
                    size,
                    places,
                    line,
                    rise,
                    under,
                    top: places[0].y + rise,
                    foot: ending.y + ending.height - rise,
                    end: ending.x + ending.width
                };
            }

            // The height of a capital, in ems, in both typefaces.
            readonly property real capitals: .708

            readonly property real side: Math.max(0, Math.min(20, (parent.width - width) / 2))
            x: Math.round(Math.max(side, Math.min(parent.width - width - side, settings.area.x + (settings.area.width - width) / 2)))
            y: Math.round(Math.max(settings.top, Math.min(floor - height, (start + end - height) / 2)))
            width: Math.round(Math.max(Math.min(settings.area.width, parent.width), Math.min(440, parent.width - 40)))
            height: Math.round(Math.max(end - start, Math.min(320, floor - settings.top)))

            Keys.onPressed: event => {
                const key = event.key;
                if (settings.shortcuts)
                    keyboard.note(event, true);
                if (event.modifiers & (Qt.ControlModifier | Qt.MetaModifier | Qt.AltModifier)) {
                    if (key === Qt.Key_Comma && event.modifiers === Qt.ControlModifier)
                        settings.close();
                    return;
                }
                const focused = answers.focusedIndex();
                if (key === Qt.Key_Left || key === Qt.Key_Right) {
                    settings.go(settings.at + (key === Qt.Key_Right ? 1 : -1));
                    forceActiveFocus();
                } else if (settings.formats && (key === Qt.Key_Up || key === Qt.Key_Down)) {
                    panes.focusOn(0);
                } else if (key === Qt.Key_Up || key === Qt.Key_Down) {
                    answers.focusOn(focused + (key === Qt.Key_Down ? 1 : -1));
                } else if (key === Qt.Key_Backspace && settings.formats) {
                    settings.find = settings.find.slice(0, -1);
                } else if (!type(event.text.toUpperCase())) {
                    return;
                }
                event.accepted = true;
            }

            Keys.onReleased: event => {
                if (settings.shortcuts)
                    keyboard.note(event, false);
            }

            // A time in seconds, or the start of a format or a camera maker.
            function type(text: string): bool {
                const pause = Date.now() - typedAt;
                if (settings.current.key === "interval" && /^\d$/.test(text)) {
                    typed = ((pause < 900 ? typed : "") + text).slice(-4);
                    settings.session.interval = Math.max(1, Math.min(3600, Number(typed)));
                } else if (settings.formats && !settings.asking && /^[A-Z0-9]$/.test(text)) {
                    const known = panes.available.split("|");
                    const found = [pause < 2000 ? settings.find + text : text, text].find(text => known.some(name => Formats.matches(name, text)));
                    if (!found)
                        return false;
                    settings.find = found;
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
                readonly property string names: settings.named ? settings.all.slice(settings.groups[settings.group].from, settings.groups[settings.group].to + 1).map(setting => setting.name).join("|") : ""
                model: names ? names.split("|") : []
                delegate: AbstractButton {
                    id: heading
                    required property int index
                    required property string modelData
                    readonly property var place: page.headings[index] ?? ({})
                    readonly property int setting: settings.groups[settings.group].from + index
                    readonly property bool open: settings.at === setting
                    objectName: "heading" + modelData
                    x: place.x ?? 0
                    y: place.y ?? 0
                    width: place.width ?? 0
                    height: page.lineHeight
                    focusPolicy: Qt.NoFocus
                    text: modelData
                    Accessible.role: Accessible.PageTab
                    Accessible.selected: open
                    onClicked: settings.go(setting)
                    contentItem: Item {
                        Text {
                            id: title
                            anchors.centerIn: parent
                            text: heading.text
                            color: "white"
                            font.family: settings.typeface
                            font.pixelSize: page.headingSize
                            font.weight: Font.Bold
                            font.letterSpacing: .6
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
                                settings.go(heading.setting);
                        }
                    }
                }
            }

            Label {
                objectName: "aboutVersion"
                visible: settings.about
                x: page.margin
                y: page.layout.top - height - (page.large ? 8 : 4)
                height: page.lineHeight
                verticalAlignment: Text.AlignVCenter
                text: qsTr("VERSION %1").arg(Qt.application.version)
                font.pixelSize: page.headingSize
                font.weight: Font.Bold
                font.letterSpacing: .6
            }

            // The formats take the whole page.
            FocusScope {
                id: grid
                readonly property int edge: page.large ? 26 : page.high ? 18 : 12
                readonly property int head: page.high ? 64 : 46
                readonly property rect whole: veil.outgrown ? Qt.rect(veil.x, veil.y, veil.width, veil.height) : settings.whole
                visible: settings.formats
                width: parent.width
                height: parent.height

                Label {
                    id: question
                    x: grid.edge
                    height: grid.head
                    verticalAlignment: Text.AlignVCenter
                    text: qsTr("MAKE SHOTVIEW THE DEFAULT FOR")
                    font.pixelSize: page.large ? 18 : 12
                    font.weight: Font.Bold
                    font.letterSpacing: page.large ? 1.6 : 1
                    Accessible.role: Accessible.Heading
                }
                // What was typed, or the maker of the format under the pointer.
                Label {
                    objectName: "formatCaption"
                    x: closer.x - width - 6
                    height: grid.head
                    verticalAlignment: Text.AlignVCenter
                    text: panes.caption
                    font.pixelSize: question.font.pixelSize
                    font.weight: Font.Bold
                    font.letterSpacing: 1
                }
                Label {
                    visible: !panes.available
                    x: grid.edge
                    y: grid.head
                    width: parent.width - 2 * grid.edge
                    wrapMode: Text.WordWrap
                    font.letterSpacing: .3
                    text: settings.defaultViewer?.status ?? ""
                }
                FormatPanes {
                    id: panes
                    x: grid.edge
                    y: grid.head
                    width: parent.width - 2 * grid.edge
                    height: parent.height - grid.head - grid.edge
                    visible: settings.formats && settings.visible
                    defaultViewer: settings.defaultViewer
                    animate: settings.animate
                    typeface: settings.typeface
                    picture: settings.picture
                    turn: settings.turn
                    whole: Qt.rect(grid.whole.x - page.x - x, grid.whole.y - page.y - y, grid.whole.width, grid.whole.height)
                    asked: settings.asking ? settings.asked : ""
                    find: settings.find
                    onChosen: format => settings.toggle(format)
                    onExited: {
                        grid.focus = false;
                        page.forceActiveFocus();
                    }
                    onSearched: settings.find = ""
                }
            }

            ShortcutKeys {
                id: keyboard
                objectName: "shortcutKeys"
                width: parent.width
                height: parent.height
                visible: settings.shortcuts && settings.visible
                animate: settings.animate
                typeface: settings.typeface
                picture: settings.picture
                turn: settings.turn
                whole: Qt.rect(grid.whole.x - page.x, grid.whole.y - page.y, grid.whole.width, grid.whole.height)
                head: page.high ? 78 : 46
                edge: page.large ? 48 : 14
            }

            FocusScope {
                id: answers

                // The words rise into place whenever others take over.
                readonly property string screen: settings.at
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
                    model: settings.about || settings.current.key === "dim" ? [] : settings.choices
                    delegate: AbstractButton {
                        id: choice
                        required property int index
                        required property string modelData
                        readonly property var place: page.layout.places[index] ?? ({})
                        readonly property bool on: settings.isOn(index)

                        objectName: "choice" + index
                        x: place.x ?? 0
                        y: place.y ?? 0
                        width: place.width ?? 0
                        height: place.height ?? 0
                        focusPolicy: Qt.TabFocus
                        text: modelData.replace("\n", " ")
                        Accessible.role: Accessible.RadioButton
                        Accessible.checkable: true
                        Accessible.checked: on
                        Accessible.onPressAction: settings.choose(index)
                        onClicked: settings.choose(index)
                        Keys.onReturnPressed: event => {
                            if (!event.isAutoRepeat)
                                click();
                        }
                        Keys.onEnterPressed: click()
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
                                lit: hover.hovered
                                fill: choice.on ? 1 : 0
                                Behavior on fill {
                                    enabled: settings.animate
                                    NumberAnimation {
                                        duration: 280
                                        easing.type: Easing.OutCubic
                                    }
                                }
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

                LightWord {
                    objectName: "aboutWord"
                    visible: settings.about
                    x: page.layout.places[0]?.x ?? 0
                    y: page.layout.top
                    width: page.layout.places[0]?.width ?? 0
                    height: page.layout.size * page.capitals
                    text: settings.listing
                    face: ruler.font
                    size: page.layout.size
                    fill: 1
                    Accessible.role: Accessible.Heading
                    Accessible.name: "ShotView"
                }

                // Where the maps come from, on the page's foot.
                Item {
                    id: credits
                    readonly property int lead: page.large ? 24 : page.high ? 18 : 12
                    visible: settings.about
                    x: page.margin
                    y: page.height - page.foot - height
                    width: page.width - 2 * page.margin
                    height: sources.y + sources.height

                    Rectangle {
                        objectName: "aboutRule"
                        width: parent.width
                        height: 1
                        color: "#4dffffff"
                    }
                    Label {
                        objectName: "aboutMaps"
                        y: credits.lead
                        height: 16
                        verticalAlignment: Text.AlignVCenter
                        opacity: .82
                        text: qsTr("MAPS")
                        font.pixelSize: 12
                    }
                    Flow {
                        id: sources
                        // The gap beside a link belongs to it, so that lines stand closer than links.
                        readonly property int gap: page.margin - spacing
                        y: credits.lead + 22
                        width: parent.width + gap
                        spacing: 6
                        Repeater {
                            model: [["OpenFreeMap", "https://openfreemap.org/"], ["© OpenMapTiles", "https://openmaptiles.org/"], ["© OpenStreetMap", "https://www.openstreetmap.org/copyright"]]
                            delegate: Item {
                                id: source
                                required property int index
                                required property var modelData
                                width: link.width + sources.gap
                                height: link.height
                                AbstractButton {
                                    id: link
                                    objectName: "aboutLink" + source.index
                                    focusPolicy: Qt.TabFocus
                                    text: source.modelData[0]
                                    Accessible.role: Accessible.Link
                                    onClicked: Qt.openUrlExternally(source.modelData[1])
                                    Keys.onReturnPressed: event => {
                                        if (!event.isAutoRepeat)
                                            click();
                                    }
                                    Keys.onEnterPressed: event => {
                                        if (!event.isAutoRepeat)
                                            click();
                                    }
                                    background: Rectangle {
                                        visible: link.visualFocus
                                        anchors.fill: parent
                                        anchors.margins: -5
                                        color: "transparent"
                                        border.color: "white"
                                        border.width: 2
                                    }
                                    contentItem: Text {
                                        height: 24
                                        verticalAlignment: Text.AlignVCenter
                                        text: link.text
                                        color: "white"
                                        font.family: settings.typeface
                                        font.pixelSize: 17
                                        font.weight: Font.Medium
                                        Rectangle {
                                            y: parent.baselineOffset + 5
                                            width: parent.width
                                            height: 1
                                            color: "#66ffffff"
                                        }
                                    }
                                    HoverHandler {
                                        cursorShape: Qt.PointingHandCursor
                                    }
                                }
                            }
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
                anchors.margins: settings.formats ? (grid.head - height) / 2 : 10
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
                            objectName: "frameName"
                            anchors.fill: parent
                            anchors.margins: 2
                            opacity: frames.gathered
                            horizontalAlignment: Text.AlignHCenter
                            verticalAlignment: Text.AlignVCenter
                            wrapMode: Text.WordWrap
                            text: frame.text
                            font.pixelSize: frames.frameWidth > 116 ? 12 : frames.frameWidth > 70 ? 10 : 9
                            font.letterSpacing: frames.frameWidth > 116 ? 1.2 : frames.frameWidth > 70 ? .4 : .2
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
