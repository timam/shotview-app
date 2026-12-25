import QtQuick

// Asks before a photo goes to the Trash. It waits for an answer.
OfferStrip {
    id: offer

    // The photo asked about, or empty.
    required property string target
    readonly property bool recycle: Qt.platform.os === "windows"
    readonly property var parts: target.split(/[\\/]/)
    readonly property string sentence: (recycle ? qsTr("Move “%1” from “%2” to the Recycle Bin?") : qsTr("Move “%1” from “%2” to the Trash?")).arg(parts[parts.length - 1]).arg(parts[parts.length - 2] ?? "")

    signal accepted
    signal closed

    spread: 3
    visible: opacity > 0 && target !== ""
    Accessible.name: sentence
    // Return answers yes, as in a macOS dialog.
    onTargetChanged: {
        if (target)
            yes.forceActiveFocus(Qt.TabFocusReason);
    }

    Row {
        opacity: offer.clarity
        Text {
            width: offer.fullWidth - yes.width - no.width - 2
            height: offer.height
            horizontalAlignment: Text.AlignHCenter
            verticalAlignment: Text.AlignVCenter
            text: offer.recycle ? qsTr("MOVE TO RECYCLE BIN?") : qsTr("MOVE TO TRASH?")
            textFormat: Text.PlainText
            color: "white"
            font: yes.font
            Accessible.ignored: true
        }
        Rectangle {
            width: 1
            height: offer.height
            color: "#33ffffff"
        }
        OfferButton {
            id: yes
            objectName: "confirmTrash"
            width: 72
            text: qsTr("YES")
            font.letterSpacing: 1.5
            font.weight: Font.DemiBold
            Accessible.name: offer.sentence + " " + text
            Keys.onReturnPressed: clicked()
            Keys.onEnterPressed: clicked()
            // Space plays the slideshow elsewhere, so it must not delete here.
            Keys.onSpacePressed: {}
            onClicked: offer.accepted()
        }
        Rectangle {
            width: 1
            height: offer.height
            color: "#33ffffff"
        }
        OfferButton {
            id: no
            objectName: "keepPhoto"
            width: 35
            glyph: "close"
            glyphSize: 14
            hint: qsTr("Keep")
            Keys.onReturnPressed: clicked()
            Keys.onEnterPressed: clicked()
            onClicked: offer.closed()
        }
    }
}
