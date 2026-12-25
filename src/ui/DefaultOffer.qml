pragma ComponentBehavior: Bound

import QtQuick

// One quiet question where the filmstrip parts. It leaves by itself when ignored.
Item {
    id: offer

    required property string thumbnail
    // The open photo's format, and those ShotView could still open by default.
    required property string format
    required property var formats
    // Empty, "ask", "waiting" or "done", as in DefaultViewer.
    required property string step
    // Thumbnail places the filmstrip has moved aside on each side, from 0 to 2.
    required property real parted
    required property int stride
    property string chosen
    readonly property int fullWidth: 5 * stride - 8
    readonly property var choices: ["JPEG", "HEIC", "PNG"].filter(name => formats.includes(name)).concat(formats.filter(name => !["JPEG", "HEIC", "PNG"].includes(name)))
    readonly property string typeface: Qt.platform.os === "osx" ? "Avenir Next" : "Segoe UI"

    signal accepted(format: string)
    signal closed

    // Grows out of the open photo's thumbnail, and shrinks back into it.
    width: parted > 1 ? 104 + (fullWidth - 104) * (parted - 1) : 60 + 44 * parted
    height: 32
    opacity: Math.min(1, parted)
    visible: opacity > 0 && step !== "waiting"
    Accessible.role: Accessible.Grouping
    Accessible.name: qsTr("Open %1 photos in ShotView by default?").arg(chosen)
    onStepChanged: {
        if (step === "ask")
            chosen = format;
        else
            menu.close();
    }

    Timer {
        interval: offer.step === "done" ? 2500 : 12000
        running: offer.step === "done" || (offer.step === "ask" && !hover.hovered && !menu.visible && !choose.activeFocus && !accept.activeFocus && !decline.activeFocus)
        onTriggered: offer.closed()
    }
    HoverHandler {
        id: hover
    }

    PhotoBack {
        anchors.fill: parent
        photo: offer.visible ? offer.thumbnail : ""
        stride: offer.width
        slot: 0
        slots: 1
    }
    // Keeps the white words readable over a snow scene.
    Rectangle {
        anchors.fill: parent
        color: "#40090a0d"
        border.color: "#33ffffff"
    }

    component Part: PhotoButton {
        id: part
        height: offer.height
        font.family: offer.typeface
        font.pixelSize: 11
        font.weight: Font.Medium
        labelLimit: width - 30
        background: Rectangle {
            color: part.down ? "#33ffffff" : part.hovered || part.visualFocus ? "#24ffffff" : "transparent"
            border.color: "white"
            border.width: part.visualFocus ? 1 : 0
        }
    }
    component Divider: Rectangle {
        width: 1
        height: offer.height
        color: "#33ffffff"
    }

    Row {
        id: question
        anchors.centerIn: parent
        enabled: offer.step === "ask"
        opacity: Math.max(0, 4 * offer.parted - 7)
        visible: opacity > 0
        Part {
            id: choose
            objectName: "chooseDefault"
            width: offer.stride + 20
            text: offer.chosen
            hint: qsTr("Choose a format")
            font.letterSpacing: 1
            font.weight: Font.DemiBold
            dropdown: true
            onClicked: menu.open()
        }
        Divider {}
        Part {
            id: accept
            objectName: "acceptDefault"
            width: offer.fullWidth - choose.width - decline.width - 2
            labelLimit: width
            text: qsTr("SET AS DEFAULT")
            font.letterSpacing: offer.stride < 56 ? 1 : 1.5
            onClicked: offer.accepted(offer.chosen)
        }
        Divider {}
        Part {
            id: decline
            objectName: "declineDefault"
            width: 35
            glyph: "close"
            glyphSize: 14
            hint: qsTr("Not Now")
            onClicked: offer.closed()
        }
    }
    Text {
        objectName: "defaultDone"
        anchors.centerIn: parent
        visible: offer.step === "done"
        text: "✓  " + offer.chosen
        textFormat: Text.PlainText
        color: "white"
        font: choose.font
        Accessible.name: qsTr("%1 photos now open in ShotView").arg(offer.chosen)
    }

    FormatMenu {
        id: menu
        objectName: "chooseDefaultMenu"
        prefix: "chooseDefaultOption"
        y: -height - 6
        names: offer.choices
        chosen: offer.chosen
        onPicked: format => offer.chosen = format
    }
}
