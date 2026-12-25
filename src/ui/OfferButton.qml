import QtQuick

// An answer on an OfferStrip.
PhotoButton {
    id: button

    height: 32
    font.family: Qt.platform.os === "osx" ? "Avenir Next" : "Segoe UI"
    font.pixelSize: 11
    font.weight: Font.Medium
    labelLimit: width - 30
    background: Rectangle {
        color: button.down ? "#33ffffff" : button.hovered || button.visualFocus ? "#24ffffff" : "transparent"
        border.color: "white"
        border.width: button.visualFocus ? 1 : 0
    }
}
