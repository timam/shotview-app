import QtQuick
import "formats.js" as Formats

// One quiet question where the filmstrip parts. It leaves by itself when ignored.
OfferStrip {
    id: offer

    // The open photo's format.
    required property string format
    // Empty, "ask", "waiting" or "done", as in DefaultViewer.
    required property string step
    readonly property string sentence: Formats.question(format)

    signal accepted(format: string)
    signal closed

    spread: 3
    visible: opacity > 0 && step !== "" && step !== "waiting"
    Accessible.name: sentence

    Timer {
        interval: offer.step === "done" ? 2500 : 12000
        running: offer.step === "done" || (offer.step === "ask" && !hover.hovered && !accept.activeFocus && !decline.activeFocus)
        onTriggered: offer.closed()
    }
    HoverHandler {
        id: hover
    }

    Row {
        anchors.centerIn: parent
        enabled: offer.step === "ask"
        opacity: offer.clarity
        visible: opacity > 0
        Text {
            objectName: "defaultQuestion"
            width: offer.fullWidth - accept.width - decline.width - 2
            height: offer.height
            padding: 3
            leftPadding: 8
            rightPadding: 8
            horizontalAlignment: Text.AlignHCenter
            verticalAlignment: Text.AlignVCenter
            text: offer.sentence
            textFormat: Text.PlainText
            color: "white"
            font.family: accept.font.family
            font.pixelSize: accept.font.pixelSize
            font.weight: accept.font.weight
            font.letterSpacing: offer.stride < 56 ? 1 : 1.5
            // Long format names and narrow windows wrap and shrink the words.
            fontSizeMode: Text.Fit
            wrapMode: Text.WordWrap
            minimumPixelSize: 6
            Accessible.ignored: true
        }
        Rectangle {
            width: 1
            height: offer.height
            color: "#33ffffff"
        }
        OfferButton {
            id: accept
            objectName: "acceptDefault"
            width: 60
            text: qsTr("YES")
            font.letterSpacing: 1.5
            font.weight: Font.DemiBold
            Accessible.name: offer.sentence + " " + text
            onClicked: offer.accepted(offer.format)
        }
        Rectangle {
            width: 1
            height: offer.height
            color: "#33ffffff"
        }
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
        text: "✓  " + offer.format
        textFormat: Text.PlainText
        color: "white"
        font: accept.font
        Accessible.name: qsTr("%1 photos now open in ShotView").arg(offer.format)
    }
}
