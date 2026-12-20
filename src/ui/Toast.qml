import QtQuick

// One quiet line over the photo. It leaves by itself unless the pointer or keyboard is on it.
ViewerOverlay {
    id: toast

    required property string message
    required property string action
    property int lifetime: action ? 8000 : 4000

    signal acted
    signal dismissed

    function restart() {
        // Keep the words while the toast fades out.
        label.text = message;
        link.text = action;
        if (timer.running)
            timer.restart();
    }

    shown: message !== ""
    width: row.width + 30
    height: Math.max(40, label.height + 20)
    Component.onCompleted: {
        if (message)
            restart();
    }

    Timer {
        id: timer
        interval: toast.lifetime
        running: toast.shown && !hover.hovered && !toast.held
        onTriggered: toast.dismissed()
    }
    HoverHandler {
        id: hover
    }
    Rectangle {
        anchors.fill: parent
        radius: 20
        color: "#a3000000"
    }
    Row {
        id: row
        x: 20
        anchors.verticalCenter: parent.verticalCenter
        spacing: 10

        Text {
            id: label
            objectName: "toastText"
            anchors.verticalCenter: parent.verticalCenter
            width: Math.min(implicitWidth, toast.parent.width - 100 - (link.visible ? link.width : 0))
            wrapMode: Text.WordWrap
            textFormat: Text.PlainText
            color: "#ffffff"
            font.pixelSize: 15
            Accessible.role: Accessible.AlertMessage
            Accessible.name: text
        }
        PhotoButton {
            id: link
            objectName: "toastAction"
            anchors.verticalCenter: parent.verticalCenter
            visible: text !== ""
            height: 30
            font.pixelSize: 15
            font.weight: Font.DemiBold
            labelColor: "#ffc985"
            onClicked: toast.acted()
        }
        PhotoButton {
            objectName: "toastClose"
            anchors.verticalCenter: parent.verticalCenter
            width: 30
            height: 30
            glyph: "close"
            glyphSize: 15
            hint: qsTr("Close message")
            onClicked: toast.dismissed()
        }
    }
}
