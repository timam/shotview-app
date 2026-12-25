pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls.Basic
import "scenes.js" as Scenes

// ShotView opened without a photo. The landscape opens one, and each frame of the strip is a format
// that ShotView can become the default for.
Item {
    id: empty

    // Only macOS lets ShotView ask to become the default.
    required property var defaultViewer
    required property bool animate
    // Room the window's controls need at the top.
    required property int header
    // Leaves only the landscape, behind Preferences, which puts its frames in this row.
    required property bool wordless
    property bool dropping: false
    readonly property string photo: Scenes.scenes[scene].photo
    readonly property var photos: ["JPEG", "HEIC", "PNG", "TIFF", "WEBP"].map(name => Scenes.scenes[name].photo)
    readonly property real row: strip.y + 24
    readonly property rect area: Qt.rect(landscapes.x, landscapes.y, landscapes.width, landscapes.height)

    readonly property var names: ["JPEG", "HEIC", "PNG", "TIFF", "WEBP", "RAW"]
    readonly property var formats: defaultViewer?.formats ?? []
    readonly property var defaults: defaultViewer?.defaults ?? []
    // Empty for the first words, or the format under the pointer.
    property string at
    // The format macOS is asking about.
    property string asked
    readonly property bool asking: asked !== "" && !!defaultViewer?.busy
    readonly property bool allSet: strip.visible && names.every(opens)
    readonly property string scene: dropping || !at ? (allSet ? "NIGHT" : "OPEN") : at
    readonly property bool narrow: width <= 740
    readonly property string typeface: Qt.platform.os === "osx" ? "Avenir Next" : "Segoe UI"

    signal openRequested

    function opens(name: string): bool {
        return name === "RAW" ? raws.names.some(raw => defaults.includes(raw)) : defaults.includes(name);
    }

    function point(name: string) {
        if (asking)
            return;
        rest.stop();
        asked = "";
        at = name;
    }

    function choose(name: string) {
        asked = at === "RAW" ? "RAW" : name;
        if (defaults.includes(name))
            defaultViewer.giveBack(name);
        else
            defaultViewer.makeDefault(name);
    }

    onAskingChanged: {
        // Time to see the word rise, unless the pointer is still on it.
        if (!asking && asked) {
            rest.interval = opens(asked) ? 1800 : 500;
            rest.restart();
        }
    }
    onVisibleChanged: {
        if (visible)
            defaultViewer?.refresh();
    }
    onDefaultViewerChanged: {
        if (visible)
            defaultViewer?.refresh();
    }

    // A default can change in Finder while ShotView is in the background.
    Connections {
        target: Application
        function onStateChanged() {
            if (empty.visible && Application.state === Qt.ApplicationActive)
                empty.defaultViewer?.refresh();
        }
    }
    Timer {
        id: rest
        onTriggered: {
            if (!stripHover.hovered)
                empty.point("");
        }
    }

    Button {
        id: landscapes
        objectName: "openPhoto"

        readonly property real clearTop: empty.narrow && empty.height > 530 ? 76 : Math.max(empty.height > 530 ? 52 : 12, empty.header + 8)
        readonly property real below: strip.visible ? strip.height + 24 + 16 : 16

        width: Math.min(empty.narrow ? empty.width - 28 : empty.width * .75, (empty.height - clearTop - below) * 1.5)
        height: width / 1.5
        x: (empty.width - width) / 2
        y: Math.max(clearTop, (empty.height - height - below + 16) / 2)
        padding: 0
        focusPolicy: Qt.TabFocus
        hoverEnabled: true
        clip: true
        text: qsTr("Open a photo")
        onClicked: {
            if (!empty.asking)
                empty.openRequested();
        }
        background: Item {}
        contentItem: Item {
            Repeater {
                model: ["OPEN", "NIGHT"].concat(empty.names)
                delegate: Loader {
                    id: place
                    required property string modelData
                    readonly property bool current: empty.scene === modelData
                    readonly property bool home: modelData === "OPEN" || modelData === "NIGHT"
                    property bool seen: false
                    readonly property bool ready: status === Loader.Ready && !!(item as Landscape)?.ready
                    // The last landscape stays under the next one while that fades in.
                    onCurrentChanged: {
                        seen = seen || current;
                        if (!current)
                            leave.restart();
                    }
                    Component.onCompleted: seen = current
                    anchors.fill: parent
                    active: seen && empty.visible
                    z: current ? 1 : 0
                    opacity: ready && (current || leave.running) ? 1 : 0
                    visible: opacity > 0
                    Behavior on opacity {
                        enabled: empty.animate
                        NumberAnimation {
                            duration: 350
                        }
                    }
                    Timer {
                        id: leave
                        interval: 350
                    }
                    sourceComponent: Landscape {
                        scene: Scenes.scenes[place.modelData]
                        animate: empty.animate
                        wordless: empty.wordless
                        word: empty.dropping && place.home ? qsTr("DROP") : ""
                        sink: !place.ready ? 120 : !place.current ? 90 : !place.home ? (empty.opens(place.modelData) ? 0 : 26) : landscapes.hovered ? -10 : 0
                    }
                }
            }
            Text {
                y: parent.height * .611
                anchors.horizontalCenter: parent.horizontalCenter
                visible: !empty.at && !empty.dropping && !empty.wordless
                text: qsTr("OR DROP ONE")
                color: "white"
                style: Text.Raised
                styleColor: "#99090a10"
                font.family: empty.typeface
                font.pixelSize: Math.max(11, 15 * landscapes.width / 1080)
                font.weight: Font.DemiBold
                font.letterSpacing: 3
                z: 2
            }
            Rectangle {
                visible: landscapes.visualFocus
                anchors.fill: parent
                color: "transparent"
                border.color: "white"
                border.width: 2
                z: 2
            }
        }
        HoverHandler {
            cursorShape: Qt.PointingHandCursor
        }
    }

    // Clicks between the frames must not count as backdrop clicks, which close the viewer.
    MouseArea {
        anchors.fill: strip
        visible: strip.visible
    }

    Row {
        id: strip
        objectName: "formatStrip"
        readonly property real frame: Math.min(124, (empty.width - 28 - 5 * spacing) / 6)
        anchors.horizontalCenter: parent.horizontalCenter
        y: landscapes.y + landscapes.height + 24
        height: 74
        spacing: 8
        opacity: empty.wordless ? 0 : 1
        visible: empty.height > 530 && empty.formats.length + empty.defaults.length > 0

        HoverHandler {
            id: stripHover
            onHoveredChanged: {
                if (!hovered && !rest.running && !raws.visible)
                    empty.point("");
            }
        }

        Repeater {
            model: empty.names
            delegate: AbstractButton {
                id: format
                required property string modelData
                readonly property bool set: empty.opens(modelData)
                readonly property bool pointed: empty.at === modelData
                objectName: "format" + modelData
                width: strip.frame
                height: strip.height
                focusPolicy: Qt.TabFocus
                hoverEnabled: true
                enabled: !empty.asking
                opacity: empty.asking && empty.asked !== modelData ? .3 : 1
                text: modelData
                Accessible.name: set ? qsTr("%1, opens in ShotView").arg(modelData) : qsTr("Set %1 as default").arg(modelData)
                Accessible.description: offer.text
                onHoveredChanged: {
                    if (hovered)
                        empty.point(modelData);
                }
                onVisualFocusChanged: {
                    if (visualFocus)
                        empty.point(modelData);
                }
                onClicked: {
                    empty.point(modelData);
                    // Every camera has its own RAW format, and macOS asks about each one.
                    if (modelData === "RAW")
                        raws.open();
                    else
                        empty.choose(modelData);
                }
                HoverHandler {
                    cursorShape: Qt.PointingHandCursor
                }
                Behavior on opacity {
                    enabled: empty.animate
                    NumberAnimation {
                        duration: 250
                    }
                }

                contentItem: Item {
                    Item {
                        width: parent.width
                        height: 48
                        clip: true
                        Image {
                            anchors.fill: parent
                            source: empty.visible ? Scenes.scenes[format.modelData].photo : ""
                            sourceSize.width: 124 * Screen.devicePixelRatio
                            fillMode: Image.PreserveAspectCrop
                            asynchronous: true
                            scale: format.hovered || format.visualFocus ? 1.06 : 1
                            Behavior on scale {
                                enabled: empty.animate
                                NumberAnimation {
                                    duration: 240
                                    easing.type: Easing.OutCubic
                                }
                            }
                        }
                        Rectangle {
                            anchors.fill: parent
                            color: offer.visible ? "#a3090a10" : format.pointed || format.set ? "transparent" : "#61090a10"
                            border.color: format.pointed ? "white" : format.set ? "#8cffffff" : "#29ffffff"
                            border.width: format.visualFocus ? 2 : 1
                        }
                        Text {
                            id: offer
                            anchors.centerIn: parent
                            visible: format.pointed && !empty.asking && !rest.running && format.width > 110
                            text: !format.set ? qsTr("SET AS DEFAULT") : format.modelData === "RAW" ? qsTr("CHOOSE") : qsTr("BACK TO PREVIEW")
                            color: "white"
                            font.family: empty.typeface
                            font.pixelSize: 11
                            font.weight: Font.DemiBold
                            font.letterSpacing: format.set ? .5 : 1
                        }
                    }
                    Row {
                        anchors.horizontalCenter: parent.horizontalCenter
                        y: 58
                        height: 16
                        spacing: format.width > 90 ? 7 : 4
                        Item {
                            width: 11
                            height: parent.height
                            Rectangle {
                                visible: !format.set
                                anchors.centerIn: parent
                                width: 9
                                height: 9
                                color: "transparent"
                                border.color: "white"
                            }
                            Text {
                                visible: format.set
                                anchors.centerIn: parent
                                text: "✓"
                                color: "white"
                                font: name.font
                            }
                        }
                        Text {
                            id: name
                            anchors.verticalCenter: parent.verticalCenter
                            text: format.modelData
                            color: "white"
                            style: Text.Raised
                            styleColor: "#80090a10"
                            font.family: empty.typeface
                            font.pixelSize: format.width > 90 ? 12 : 10
                            font.weight: Font.DemiBold
                            font.letterSpacing: format.width > 90 ? 1.5 : .5
                        }
                    }
                }
            }
        }
    }

    FormatMenu {
        id: raws
        objectName: "rawFormats"
        prefix: "rawFormat"
        names: empty.defaultViewer?.rawFormats ?? []
        ticked: empty.defaults
        x: strip.x + strip.width - width
        y: strip.y - height - 6
        onPicked: format => empty.choose(format)
        onClosed: rest.restart()
    }
}
