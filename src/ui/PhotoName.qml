pragma ComponentBehavior: Bound

import QtQuick

// The file name without its format, set as a quiet caption.
Row {
    id: name

    required property string fileName
    // The widest the name may grow before its start elides.
    property real length: 320

    readonly property int dot: fileName.lastIndexOf(".")
    readonly property string stem: dot > 0 ? fileName.slice(0, dot) : fileName
    readonly property string suffix: /[_-]?\d{3,}$/.exec(stem)?.[0] ?? ""

    width: Math.min(base.implicitWidth + sequence.implicitWidth, length)
    Accessible.role: Accessible.StaticText
    Accessible.name: fileName

    // The number at the end stays whole; the start elides first.
    Text {
        id: base
        objectName: "photoCaption"
        anchors.verticalCenter: parent.verticalCenter
        width: Math.min(implicitWidth, Math.max(0, name.width - sequence.width))
        text: name.stem.slice(0, name.stem.length - name.suffix.length)
        font.pixelSize: 12
        textFormat: Text.PlainText
        elide: Text.ElideRight
        color: "#8cffffff"
    }
    Text {
        id: sequence
        objectName: "photoSequence"
        anchors.verticalCenter: parent.verticalCenter
        width: Math.min(implicitWidth, name.width)
        text: name.suffix
        font.pixelSize: 12
        elide: Text.ElideLeft
        color: "#8cffffff"
    }
}
