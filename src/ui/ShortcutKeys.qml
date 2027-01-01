pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Shapes

// The keys ShotView uses, where they are on a keyboard, with the photo showing through them.
// Holding or clicking ⌘ shows what the keys do with it. Nothing pressed here is carried out.
// shortcut: places follow the US keyboard; ask the system for its layout when others need theirs.
Item {
    id: board

    required property bool animate
    required property string typeface
    // The open photo, how far it is turned, and where all of it is on this page.
    required property string picture
    required property int turn
    required property rect whole
    // Room for ESC and the close button.
    required property int head
    required property int edge

    readonly property bool mac: Qt.platform.os === "osx"
    // Each row of keys, and how wide those are that are not square.
    readonly property var rows: ["` 1 2 3 4 5 6 7 8 9 0 - + DELETE", "TAB Q W E R T Y U I O P [ ] \\", "CAPS A S D F G H J K L ; ' RETURN", "SHIFT Z X C V B N M , . / RSHIFT", "FN CTRL ALT CMD SPACE RCMD RALT LEFT UPDOWN RIGHT"].map(row => row.split(" "))
    readonly property var widths: ({
            DELETE: 2,
            TAB: 1.5,
            "\\": 1.5,
            CAPS: 1.8,
            RETURN: 2.2,
            SHIFT: 2.35,
            RSHIFT: 2.65,
            CMD: 1.25,
            SPACE: 5,
            RCMD: 1.25,
            LEFT: 1.25,
            RIGHT: 1.25
        })
    // What the keys do, by the keys held with them.
    readonly property var layers: ({
            "": {
                "1": qsTr("ACTUAL SIZE"),
                "0": qsTr("FIT"),
                "-": qsTr("SMALLER"),
                "+": qsTr("LARGER"),
                DELETE: qsTr("TRASH"),
                R: qsTr("ROTATE"),
                T: qsTr("FILMSTRIP"),
                I: qsTr("INFO"),
                O: qsTr("OPEN"),
                F: qsTr("FIT TO SCREEN"),
                G: qsTr("GRID"),
                H: qsTr("FAVORITE"),
                CMD: qsTr("MORE"),
                SPACE: qsTr("SLIDESHOW"),
                LEFT: qsTr("PREVIOUS"),
                RIGHT: qsTr("NEXT"),
                UPDOWN: qsTr("RAW / JPG"),
                // Not on Windows yet.
                E: mac ? qsTr("OPEN IN") : undefined
            },
            SHIFT: {
                R: qsTr("ROTATE LEFT"),
                E: mac ? qsTr("OTHER APP") : undefined
            },
            CMD: mac ? {
                DELETE: qsTr("TRASH"),
                W: qsTr("CLOSE"),
                O: qsTr("OPEN"),
                S: qsTr("SAVE ROTATION"),
                C: qsTr("COPY PHOTO"),
                Z: qsTr("UNDO TRASH"),
                M: qsTr("MINIMIZE"),
                ",": qsTr("PREFERENCES"),
                SHIFT: qsTr("MORE"),
                ALT: qsTr("MORE")
            } : {
                O: qsTr("OPEN"),
                S: qsTr("SAVE ROTATION")
            },
            "SHIFT CMD": mac ? {
                R: qsTr("SHOW IN FINDER"),
                O: qsTr("OPEN FOLDER")
            } : {},
            "ALT CMD": mac ? {
                C: qsTr("COPY PATH")
            } : {}
        })
    readonly property var used: Object.keys(layers).reduce((all, name) => [...all, ...name.split(" "), ...Object.keys(layers[name]).filter(key => layers[name][key])], [])

    // Modifiers held on the keyboard, and those left on by a click.
    property var held: []
    property var kept: []
    readonly property var modifiers: ["SHIFT", "ALT", "CMD"].filter(key => held.includes(key) || kept.includes(key))
    readonly property var actions: layers[modifiers.join(" ")] ?? ({})
    property string pressed

    // Unused keys go where a whole keyboard would be too small to read.
    readonly property bool full: (width - 2 * edge) / 15 >= 72
    readonly property int labelSize: width > 1200 ? 12 : 10
    readonly property var cells: arrange()

    function arrange(): var {
        const shown = full ? rows : rows.map(row => row.filter(key => used.includes(key)));
        const wide = key => full ? widths[key] ?? 1 : key === "DELETE" ? 1.7 : ["LEFT", "UPDOWN", "RIGHT"].includes(key) ? .9 : 1;
        const units = shown.map(row => row.reduce((sum, key) => sum + wide(key), 0));
        const unit = (width - 2 * edge) / Math.max(...units);
        const under = labelSize + (height > 500 ? 12 : 6);
        const tall = Math.min(unit, (height - head - 10) / rows.length - under);
        const top = head + (height - head - 10 - rows.length * (tall + under)) / 2;
        const placed = [];
        shown.forEach((row, line) => {
            let x = full ? edge : (width - units[line] * unit) / 2;
            for (const key of row) {
                placed.push({
                    key: key,
                    x: Math.round(x + 3),
                    y: Math.round(top + line * (tall + under)),
                    width: Math.round(wide(key) * unit - 6),
                    height: Math.round(tall)
                });
                x += wide(key) * unit;
            }
        });
        return placed;
    }

    function face(key: string): string {
        return (mac ? {
                CMD: "⌘",
                SHIFT: "⇧",
                ALT: "⌥",
                "-": "−",
                UPDOWN: "↑ ↓"
            } : {
                CMD: "CTRL",
                ALT: "ALT",
                DELETE: "BACKSPACE",
                "-": "−",
                UPDOWN: "↑ ↓"
            })[key] ?? key;
    }

    function keep(key: string) {
        if (modifiers.includes(key))
            kept = key === "CMD" ? [] : kept.filter(other => other !== key);
        else
            kept = key === "CMD" ? ["CMD"] : ["CMD", key];
    }

    // Shows a key going down or up.
    function note(event: var, down: bool) {
        const modifier = {
            [Qt.Key_Control]: "CMD",
            [Qt.Key_Shift]: "SHIFT",
            [Qt.Key_Alt]: "ALT"
        }[event.key];
        if (modifier) {
            held = [...held.filter(key => key !== modifier), ...(down ? [modifier] : [])];
        } else if (down) {
            pressed = {
                [Qt.Key_Left]: "LEFT",
                [Qt.Key_Right]: "RIGHT",
                [Qt.Key_Up]: "UPDOWN",
                [Qt.Key_Down]: "UPDOWN",
                [Qt.Key_Space]: "SPACE",
                [Qt.Key_Backspace]: "DELETE",
                [Qt.Key_Delete]: "DELETE",
                [Qt.Key_Equal]: "+"
            }[event.key] ?? (event.key < 128 ? String.fromCharCode(event.key) : "");
            lift.restart();
        }
    }

    function reset() {
        held = [];
        kept = [];
        pressed = "";
    }

    onVisibleChanged: reset()
    // A key let go in another app is not heard here.
    Window.onActiveChanged: held = []

    // macOS does not say when a key goes up while ⌘ is held.
    Timer {
        id: lift
        interval: 260
        onTriggered: board.pressed = ""
    }

    component Name: Text {
        color: "white"
        font.family: board.typeface
        font.pixelSize: board.labelSize
        font.weight: Font.Bold
        font.letterSpacing: board.labelSize > 10 ? .7 : .3
    }

    Name {
        id: esc
        x: board.edge
        y: board.head > 50 ? 22 : 8
        text: "ESC"
        font.pixelSize: board.full && board.head > 50 ? 24 : 16
    }
    Name {
        x: board.edge
        y: esc.y + esc.height
        text: qsTr("CLOSE")
    }

    Repeater {
        model: board.cells.length
        delegate: Item {
            id: cell
            required property int index
            readonly property var place: board.cells[index] ?? ({})
            readonly property string key: place.key ?? ""
            readonly property string action: board.actions[key] ?? ""
            readonly property bool modifier: ["CMD", "SHIFT", "ALT"].includes(key)
            readonly property bool on: board.modifiers.includes(key)
            readonly property bool lit: on || action !== ""
            readonly property bool white: on || lit && board.pressed === key
            readonly property color ink: white ? "#0c0d13" : "white"

            x: place.x ?? 0
            y: place.y ?? 0
            width: place.width ?? 0
            height: place.height ?? 0

            Rectangle {
                anchors.centerIn: parent
                visible: !cell.lit
                width: 4
                height: 4
                color: "#38ffffff"
            }
            AbstractButton {
                id: cap
                objectName: cell.lit ? "shortcut" + cell.key : ""
                anchors.fill: parent
                enabled: cell.modifier
                visible: opacity > 0
                opacity: cell.lit ? 1 : 0
                padding: 0
                focusPolicy: Qt.NoFocus
                text: board.face(cell.key)
                Accessible.role: cell.modifier ? Accessible.Button : Accessible.StaticText
                Accessible.name: text + " " + cell.action
                onClicked: board.keep(cell.key)
                Behavior on opacity {
                    enabled: board.animate
                    NumberAnimation {
                        duration: 140
                    }
                }
                background: Item {
                    clip: true
                    CalmPhoto {
                        // All keys share one copy, which loads once.
                        picture: board.visible && board.used.includes(cell.key) ? board.picture : ""
                        turn: board.turn
                        whole: Qt.rect(board.whole.x - cell.x, board.whole.y - cell.y, board.whole.width, board.whole.height)
                        animate: board.animate
                    }
                    Rectangle {
                        anchors.fill: parent
                        color: cell.white ? "white" : hover.hovered ? "#1a06070b" : "#5206070b"
                        border.color: cell.white || hover.hovered ? "white" : "#b3ffffff"
                    }
                }
                contentItem: Item {
                    Text {
                        readonly property bool word: text.length > 1
                        anchors.fill: parent
                        anchors.margins: 4
                        visible: !arrow.visible
                        horizontalAlignment: Text.AlignHCenter
                        verticalAlignment: Text.AlignVCenter
                        text: cap.text
                        color: cell.ink
                        font.family: board.typeface
                        font.weight: Font.Bold
                        font.pixelSize: Math.max(10, Math.min(cell.height, 84) * (word ? .3 : .48))
                        font.letterSpacing: cell.key === "SPACE" && board.full ? 5 : 0
                        fontSizeMode: Text.HorizontalFit
                        minimumPixelSize: 8
                    }
                    Shape {
                        id: arrow
                        anchors.centerIn: parent
                        visible: ["LEFT", "UPDOWN", "RIGHT"].includes(cell.key)
                        width: 100
                        height: 62
                        scale: Math.min(cell.height, 84) * .0052
                        rotation: cell.key === "LEFT" ? 180 : 0
                        preferredRendererType: Shape.CurveRenderer
                        ShapePath {
                            strokeColor: cell.ink
                            strokeWidth: 12
                            fillColor: "transparent"
                            joinStyle: ShapePath.MiterJoin
                            capStyle: ShapePath.FlatCap
                            PathSvg {
                                path: cell.key === "UPDOWN" ? "M19 61V5M-2 27L19 5L40 27M81 1V57M60 35L81 57L102 35" : "M2 31H92M66 4L93 31L66 58"
                            }
                        }
                    }
                }
                HoverHandler {
                    id: hover
                    enabled: cell.modifier
                    cursorShape: Qt.PointingHandCursor
                }
            }
            Name {
                objectName: text ? "shortcutName" + cell.key : ""
                visible: text !== ""
                anchors.horizontalCenter: parent.horizontalCenter
                y: parent.height + (board.height > 500 ? 4 : 1)
                text: cell.on ? "" : cell.action
                Accessible.ignored: true
            }
        }
    }
}
