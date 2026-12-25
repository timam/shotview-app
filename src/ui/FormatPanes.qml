pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls.Basic
import "formats.js" as Formats

// Every format ShotView can open, each behind a dark pane over the photo. Becoming the default lifts
// the pane, so the photo comes back as more formats open in ShotView.
Item {
    id: panes

    required property var defaultViewer
    required property bool animate
    required property string typeface
    // The open photo, how far it is turned, and where all of it is on this page.
    required property string picture
    required property int turn
    required property rect whole
    // The format macOS is asking about, while it asks.
    required property string asked
    // What was typed. Formats that match stay bright.
    required property string find

    // As text, because a list counts as changed even when it holds the same formats.
    readonly property string available: [...(defaultViewer?.formats ?? []), ...(defaultViewer?.defaults ?? [])].sort().join("|")
    readonly property var cells: Formats.arrange(available ? available.split("|") : [], width, height, ems)
    readonly property string order: cells.map(cell => cell.name).join("|")
    // The camera's name stands in its pane where there is room, and otherwise beside the title.
    readonly property bool roomy: !cells.some(cell => cell.camera && cell.height < 48)
    property string pointed
    readonly property string caption: find || (roomy ? "" : Formats.maker(pointed))

    signal chosen(string format)
    // The arrow keys left the first row.
    signal exited
    // The pointer or an arrow key took over from typing.
    signal searched

    function ems(text: string): real {
        return ruler.advanceWidth(text) / ruler.font.pixelSize;
    }

    // Cells of one maker share a pane until light or the pointer parts them.
    function plain(index: int): bool {
        const name = cells[index].name;
        return name !== pointed && name !== asked && !(defaultViewer?.defaults ?? []).includes(name);
    }

    function focusOn(index: int) {
        words.itemAt(Math.max(0, Math.min(words.count - 1, index)))?.forceActiveFocus(Qt.TabFocusReason);
    }

    // To the row above or below, at the cell nearest in the middle.
    function focusRow(index: int, by: int) {
        const from = cells[index];
        const middle = from.x + from.width / 2;
        const away = cell => Math.abs(cell.x + cell.width / 2 - middle);
        const row = cells.filter(cell => cell.row === from.row + by);
        if (row.length)
            focusOn(cells.indexOf(row.reduce((best, cell) => away(cell) < away(best) ? cell : best)));
        else if (by < 0)
            exited();
    }

    // Closes the panes over the photo, from the top left.
    function close() {
        if (animate)
            closing.restart();
    }

    property real time: 440
    NumberAnimation on time {
        id: closing
        running: false
        from: 0
        to: 440
        duration: 440
    }

    onFindChanged: {
        if (find)
            focusOn(cells.findIndex(cell => Formats.matches(cell.name, find)));
    }

    FontMetrics {
        id: ruler
        font: Qt.font({
            family: panes.typeface,
            pixelSize: 100,
            weight: Font.Bold
        })
    }

    Item {
        anchors.fill: parent
        clip: true
        // The photo with its brightest parts eased down, so that white words stand out on it.
        Image {
            objectName: "calmPhoto"
            readonly property bool turned: panes.turn % 180 !== 0
            readonly property real longest: Math.max(width, height) * Screen.devicePixelRatio
            x: panes.whole.x + (panes.whole.width - width) / 2
            y: panes.whole.y + (panes.whole.height - height) / 2
            width: turned ? panes.whole.height : panes.whole.width
            height: turned ? panes.whole.width : panes.whole.height
            rotation: panes.turn
            source: panes.visible && panes.picture ? "image://thumbnails/calm/" + encodeURIComponent(Qt.resolvedUrl(panes.picture)) : ""
            sourceSize: {
                const scale = Screen.devicePixelRatio * Math.min(1, 2560 / Math.max(1, longest));
                return Qt.size(Math.round(width * scale), Math.round(height * scale));
            }
            fillMode: Image.PreserveAspectCrop
            asynchronous: true
            retainWhileLoading: true
            cache: false
            opacity: status === Image.Ready ? 1 : 0
            Behavior on opacity {
                enabled: panes.animate
                NumberAnimation {
                    duration: 180
                }
            }
        }
    }

    Repeater {
        id: words
        model: panes.order ? panes.order.split("|") : []
        delegate: AbstractButton {
            id: cell
            required property int index
            required property string modelData
            readonly property var place: panes.cells[index] ?? ({})
            readonly property var next: panes.cells[index + 1] ?? ({})
            readonly property string maker: Formats.maker(modelData)
            readonly property bool on: (panes.defaultViewer?.defaults ?? []).includes(modelData)
            readonly property bool waiting: panes.asked === modelData
            readonly property bool lit: !panes.asked && (hover.hovered || visualFocus)
            // Light enters from the left, and waits halfway for macOS.
            property real light: waiting ? .5 : on ? 1 : 0
            readonly property bool joined: place.joined === true && panes.plain(index - 1) && panes.plain(index)
            readonly property bool joins: next.joined === true && panes.plain(index) && panes.plain(index + 1)
            readonly property real strength: panes.asked && !waiting && !on || panes.find && !Formats.matches(modelData, panes.find) ? .45 : 1
            // The start of its turn to close.
            readonly property real turn: 260 * ((place.x ?? 0) / Math.max(1, panes.width) + (place.y ?? 0) / Math.max(1, panes.height)) / 2

            objectName: "format" + modelData + "Pane"
            x: place.x ?? 0
            y: place.y ?? 0
            z: lit || waiting ? 1 : 0
            width: place.width ?? 0
            height: place.height ?? 0
            padding: 0
            text: modelData
            // One stop for the Tab key. The arrow keys move between formats.
            focusPolicy: index === 0 || activeFocus ? Qt.TabFocus : Qt.NoFocus
            Accessible.role: Accessible.CheckBox
            Accessible.checkable: true
            Accessible.checked: on
            Accessible.name: (maker + " " + text).trim()
            Accessible.description: panes.defaultViewer?.status ?? ""
            Accessible.onPressAction: panes.chosen(modelData)
            onClicked: panes.chosen(modelData)
            onVisualFocusChanged: panes.pointed = visualFocus ? modelData : ""
            Keys.onPressed: event => {
                const by = {
                    [Qt.Key_Left]: -1,
                    [Qt.Key_Right]: 1
                }[event.key];
                if (event.modifiers & (Qt.ControlModifier | Qt.MetaModifier | Qt.AltModifier))
                    return;
                if (event.key === Qt.Key_Return || event.key === Qt.Key_Enter) {
                    if (!event.isAutoRepeat)
                        click();
                } else if (event.key === Qt.Key_Space && panes.find) {
                    // Part of a maker's name.
                } else if (by) {
                    panes.focusOn(index + by);
                    panes.searched();
                } else if (event.key === Qt.Key_Up || event.key === Qt.Key_Down) {
                    panes.focusRow(index, event.key === Qt.Key_Down ? 1 : -1);
                    panes.searched();
                } else {
                    return;
                }
                event.accepted = true;
            }

            Behavior on light {
                enabled: panes.animate
                NumberAnimation {
                    duration: cell.waiting ? 180 : cell.on ? 320 : 200
                    easing.type: Easing.OutCubic
                }
            }

            background: Item {
                opacity: Math.max(0, Math.min(1, (panes.time - cell.turn) / 180))
                // The photo's own light shows between the panes.
                Rectangle {
                    x: cell.light * parent.width
                    width: parent.width - x
                    height: parent.height
                    visible: width > 0
                    color: "#40ffffff"
                }
                Rectangle {
                    readonly property int start: cell.joined ? 0 : 1
                    x: Math.max(start, cell.light * parent.width)
                    y: 1
                    width: Math.max(0, parent.width - x - (cell.joins ? 0 : 1))
                    height: parent.height - 2
                    color: "#06070b"
                    opacity: cell.lit ? .45 : .8
                    Behavior on opacity {
                        enabled: panes.animate
                        NumberAnimation {
                            duration: 120
                        }
                    }
                }
                Rectangle {
                    visible: cell.joined
                    y: Math.round(parent.height * .2)
                    width: 1
                    height: Math.round(parent.height * .6)
                    color: "#47ffffff"
                }
                // A pane over a lit cell that the pointer rests on, since a click takes it back.
                Rectangle {
                    anchors.fill: parent
                    visible: cell.lit && cell.light === 1
                    color: "#5206070b"
                }
                Rectangle {
                    anchors.fill: parent
                    visible: cell.lit || cell.waiting
                    color: "transparent"
                    border.color: "white"
                    border.width: 2
                }
            }
            contentItem: Item {
                opacity: cell.strength
                LightWord {
                    id: word
                    readonly property real wide: panes.ems(cell.text) * size
                    readonly property bool labelled: cell.place.camera === true && panes.roomy
                    x: (parent.width - wide) / 2
                    // The middle of the capitals, a little lower under a label.
                    y: parent.height / 2 - size * .354 + (labelled ? size * (size < 30 ? .22 : .13) : 0)
                    text: cell.text
                    face: ruler.font
                    size: cell.place.size ?? 12
                    lit: cell.lit
                    fill: Math.max(0, Math.min(1, (cell.light * parent.width - x) / wide))
                }
                Text {
                    visible: panes.roomy && text !== "" && (cell.place.camera ? cell.place.joined !== true || cell.lit : cell.lit)
                    x: cell.place.size < 30 ? 9 : 12
                    y: Math.max(5, Math.round(parent.height * .1))
                    text: cell.maker
                    color: "white"
                    font.family: panes.typeface
                    font.pixelSize: cell.place.size < 30 ? 9 : 11
                    font.weight: Font.Bold
                    font.letterSpacing: cell.place.size < 30 ? .7 : 1.2
                }
            }
            HoverHandler {
                id: hover
                cursorShape: Qt.PointingHandCursor
                onHoveredChanged: {
                    if (hovered)
                        panes.pointed = cell.modelData;
                    else if (panes.pointed === cell.modelData)
                        panes.pointed = "";
                }
                onPointChanged: {
                    if (hovered && panes.find)
                        panes.searched();
                }
            }
        }
    }
}
