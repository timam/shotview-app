pragma ComponentBehavior: Bound

import QtQuick

// Another app reads the photo's file, so an unsaved rotation is settled first. It waits for an answer.
OfferStrip {
    id: offer

    // The app that waits for the photo, or empty.
    required property string target
    required property bool canSave

    signal accepted(save: bool)
    signal closed

    spread: 3
    visible: opacity > 0 && target !== ""
    Accessible.name: qsTr("This photo’s rotation isn’t saved")
    onTargetChanged: {
        if (target)
            (canSave ? save : keep).forceActiveFocus(Qt.TabFocusReason);
    }

    component Answer: OfferButton {
        width: (offer.fullWidth - no.width) / (offer.canSave ? 2 : 1)
        font.letterSpacing: 1.5
        Keys.onReturnPressed: clicked()
        Keys.onEnterPressed: clicked()
    }
    component Line: Rectangle {
        width: 1
        height: offer.height
        color: "#33ffffff"
    }

    Row {
        opacity: offer.clarity
        Answer {
            id: save
            objectName: "saveAndOpen"
            visible: offer.canSave
            text: qsTr("SAVE ROTATION")
            onClicked: offer.accepted(true)
        }
        Answer {
            id: keep
            objectName: "openUnrotated"
            text: qsTr("OPEN UNROTATED")
            onClicked: offer.accepted(false)
            Line {
                visible: offer.canSave
            }
        }
        OfferButton {
            id: no
            objectName: "cancelOpenIn"
            width: 35
            glyph: "close"
            glyphSize: 14
            hint: qsTr("Cancel")
            Keys.onReturnPressed: clicked()
            Keys.onEnterPressed: clicked()
            onClicked: offer.closed()
            Line {}
        }
    }
}
