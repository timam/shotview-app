import QtQuick

// Says that a photo went to the Trash, and takes it back. It leaves by itself; ⌘Z still works then.
OfferStrip {
    id: note

    required property bool shown

    signal accepted
    signal closed

    spread: 3
    visible: opacity > 0 && shown
    Accessible.role: Accessible.AlertMessage
    Accessible.name: qsTr("Moved to Trash")

    Timer {
        interval: 6000
        running: note.visible && !hover.hovered && !undo.activeFocus && !close.activeFocus
        onTriggered: note.closed()
    }
    HoverHandler {
        id: hover
    }

    Row {
        opacity: note.clarity
        Text {
            width: note.fullWidth - undo.width - close.width - 2
            height: note.height
            horizontalAlignment: Text.AlignHCenter
            verticalAlignment: Text.AlignVCenter
            text: qsTr("MOVED TO TRASH")
            textFormat: Text.PlainText
            color: "white"
            font: undo.font
            Accessible.ignored: true
        }
        Rectangle {
            width: 1
            height: note.height
            color: "#33ffffff"
        }
        OfferButton {
            id: undo
            objectName: "undoTrash"
            width: 72
            text: qsTr("UNDO")
            font.letterSpacing: 1.5
            font.weight: Font.DemiBold
            Accessible.name: qsTr("Put the photo back")
            Keys.onReturnPressed: clicked()
            Keys.onEnterPressed: clicked()
            onClicked: note.accepted()
        }
        Rectangle {
            width: 1
            height: note.height
            color: "#33ffffff"
        }
        OfferButton {
            id: close
            objectName: "closeTrashed"
            width: 35
            glyph: "close"
            glyphSize: 14
            hint: qsTr("Close")
            Keys.onReturnPressed: clicked()
            Keys.onEnterPressed: clicked()
            onClicked: note.closed()
        }
    }
}
