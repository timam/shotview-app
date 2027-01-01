import QtQuick

// Says that a copy worked. The open photo's thumbnail turns into it, and it shrinks back by itself.
OfferStrip {
    id: note

    required property bool shown
    // Something else needs the place.
    required property bool covered
    property bool lasting: false

    signal closed

    function clear() {
        lasting = false;
        closed();
    }

    spread: 3
    visible: lasting && opacity > 0 && !covered
    onShownChanged: {
        if (shown)
            lasting = true;
    }
    onCoveredChanged: {
        if (covered)
            clear();
    }
    onOpacityChanged: {
        if (opacity === 0)
            lasting = false;
    }
    Accessible.role: Accessible.AlertMessage
    Accessible.name: qsTr("Copied")

    Text {
        objectName: "copiedText"
        anchors.centerIn: parent
        text: "✓  " + qsTr("COPIED")
        textFormat: Text.PlainText
        color: "white"
        font.family: Qt.platform.os === "osx" ? "Avenir Next" : "Segoe UI"
        font.pixelSize: 11
        font.weight: Font.DemiBold
        font.letterSpacing: 1.5
        Accessible.ignored: true
    }
}
