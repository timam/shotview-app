pragma ComponentBehavior: Bound

import QtQuick

// One quiet question where the filmstrip parts. It leaves by itself when ignored.
OfferStrip {
    id: offer

    // The open photo's format, and those ShotView could still open by default.
    required property string format
    required property var formats
    // Empty, "ask", "waiting" or "done", as in DefaultViewer.
    required property string step
    property string chosen
    readonly property var choices: ["JPEG", "HEIC", "PNG"].filter(name => formats.includes(name)).concat(formats.filter(name => !["JPEG", "HEIC", "PNG"].includes(name)))

    signal accepted(format: string)
    signal closed

    spread: 2
    visible: opacity > 0 && step !== "" && step !== "waiting"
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

    component Divider: Rectangle {
        width: 1
        height: offer.height
        color: "#33ffffff"
    }

    Row {
        id: question
        anchors.centerIn: parent
        enabled: offer.step === "ask"
        opacity: offer.clarity
        visible: opacity > 0
        OfferButton {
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
        OfferButton {
            id: accept
            objectName: "acceptDefault"
            width: offer.fullWidth - choose.width - decline.width - 2
            labelLimit: width
            text: qsTr("SET AS DEFAULT")
            font.letterSpacing: offer.stride < 56 ? 1 : 1.5
            onClicked: offer.accepted(offer.chosen)
        }
        Divider {}
        OfferButton {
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
