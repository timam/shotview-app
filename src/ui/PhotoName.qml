pragma ComponentBehavior: Bound

import QtQuick

// The file name without its format, embossed and set like a book spine.
Item {
    id: name

    required property string fileName
    required property bool compact
    // The longest the label may run, along the edge.
    property real length: 400

    readonly property int dot: fileName.lastIndexOf(".")
    readonly property string stem: dot > 0 ? fileName.slice(0, dot) : fileName
    readonly property string suffix: /[_-]?\d{3,}$/.exec(stem)?.[0] ?? ""

    implicitWidth: labels.height
    implicitHeight: labels.width
    Accessible.role: Accessible.StaticText
    Accessible.name: fileName

    Column {
        id: labels
        // Laid out as a row, then turned so it reads upward along the left edge.
        width: Math.min(base.implicitWidth + sequence.implicitWidth, name.length)
        y: width
        rotation: -90
        transformOrigin: Item.TopLeft
        spacing: 3
        Row {
            id: caption
            objectName: "photoCaption"
            readonly property font face: Qt.font({
                family: Qt.platform.os === "osx" ? "Avenir Next" : "Segoe UI",
                pixelSize: name.compact ? 11 : 13,
                weight: Font.Medium,
                letterSpacing: .15
            })
            Text {
                id: base
                width: Math.min(implicitWidth, Math.max(0, labels.width - sequence.width))
                text: name.stem.slice(0, name.stem.length - name.suffix.length)
                font: caption.face
                textFormat: Text.PlainText
                elide: Text.ElideRight
                color: "#e6ffffff"
                style: Text.Raised
                styleColor: "#8c000000"
            }
            Text {
                id: sequence
                objectName: "photoSequence"
                width: Math.min(implicitWidth, labels.width)
                text: name.suffix
                font: caption.face
                elide: Text.ElideLeft
                color: "#e6ffffff"
                style: Text.Raised
                styleColor: "#8c000000"
            }
        }
    }
}
