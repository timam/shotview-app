import QtQuick

// One quiet question about the open photo's format. It leaves by itself when ignored.
Rectangle {
    id: card

    required property string thumbnail
    required property string format
    // Empty, "ask", "waiting" or "done", as in DefaultViewer.
    required property string step
    required property bool confirms
    required property bool animate
    // Keeps the last words while the card fades out.
    property string shownStep: "ask"

    signal answered(accepted: bool)
    signal closed

    implicitWidth: 560
    implicitHeight: 80
    radius: 16
    color: "#19191b"
    border.color: "#1affffff"
    visible: opacity > 0
    enabled: step !== ""
    opacity: step ? 1 : 0
    Accessible.role: Accessible.Grouping
    Accessible.name: title.text
    onStepChanged: {
        if (step)
            shownStep = step;
    }

    Behavior on opacity {
        enabled: card.animate
        NumberAnimation {
            duration: 400
            easing.type: Easing.OutQuint
        }
    }
    Timer {
        interval: card.step === "done" ? 4000 : 12000
        running: (card.step === "ask" || card.step === "done") && !hover.hovered && !decline.activeFocus && !accept.activeFocus
        onTriggered: card.closed()
    }
    HoverHandler {
        id: hover
    }
    // Keep clicks and scrolling away from the photo underneath.
    MouseArea {
        anchors.fill: parent
        onWheel: wheel => wheel.accepted = true
    }

    Rectangle {
        id: art
        x: 16
        anchors.verticalCenter: parent.verticalCenter
        width: 66
        height: 48
        radius: 4
        color: "#ffc985"
        Image {
            anchors.fill: parent
            anchors.margins: 2
            source: card.visible ? card.thumbnail : ""
            asynchronous: true
            fillMode: Image.PreserveAspectCrop
            clip: true
        }
    }
    Column {
        anchors.left: art.right
        anchors.leftMargin: 16
        anchors.verticalCenter: parent.verticalCenter
        spacing: 2
        Text {
            id: title
            objectName: "defaultOfferTitle"
            text: card.shownStep === "ask" ? qsTr("Open %1 photos in ShotView?").arg(card.format) : card.shownStep === "waiting" ? qsTr("Waiting for macOS") : qsTr("%1 photos now open in ShotView").arg(card.format)
            textFormat: Text.PlainText
            color: "#ededed"
            font.pixelSize: 15
            font.weight: Font.Medium
        }
        Text {
            text: card.shownStep === "done" ? qsTr("Change this any time in Preferences") : !card.confirms ? qsTr("Double-click one in Finder to see it here") : card.shownStep === "ask" ? qsTr("macOS will ask you to confirm") : qsTr("Choose Use “ShotView” in the window above")
            textFormat: Text.PlainText
            color: "#a1a1a6"
            font.pixelSize: 13
        }
    }
    Text {
        visible: card.shownStep === "done"
        anchors.right: parent.right
        anchors.rightMargin: 24
        anchors.verticalCenter: parent.verticalCenter
        text: "✓"
        color: "#ededed"
        font.pixelSize: 18
        Accessible.ignored: true
    }
    Row {
        visible: card.shownStep === "ask"
        anchors.right: parent.right
        anchors.rightMargin: 16
        anchors.verticalCenter: parent.verticalCenter
        spacing: 4
        PhotoButton {
            id: decline
            objectName: "declineDefault"
            height: 32
            implicitWidth: contentItem.implicitWidth + 24
            text: qsTr("Not Now")
            labelColor: "#a1a1a6"
            font.pixelSize: 13
            font.weight: Font.Medium
            onClicked: card.answered(false)
            background: Rectangle {
                radius: 8
                color: decline.down ? "#26ffffff" : decline.hovered ? "#14ffffff" : "transparent"
                border.color: "#ffc985"
                border.width: decline.visualFocus ? 2 : 0
            }
        }
        PhotoButton {
            id: accept
            objectName: "acceptDefault"
            height: 32
            implicitWidth: contentItem.implicitWidth + 32
            text: qsTr("Set as Default")
            labelColor: "#15100a"
            font.pixelSize: 13
            font.weight: Font.Medium
            onClicked: card.answered(true)
            background: Rectangle {
                radius: 8
                color: accept.down ? "#e6b578" : accept.hovered ? "#ffd59e" : "#ffc985"
                border.color: "white"
                border.width: accept.visualFocus ? 2 : 0
            }
        }
    }
}
