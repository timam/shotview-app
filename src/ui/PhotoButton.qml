import QtQuick
import QtQuick.Controls.Basic

Button {
    id: control

    property string glyph
    property string hint: text
    property bool outlined: false
    property bool round: false
    property bool dropdown: false
    property int glyphSize: 20
    property int labelLimit: 400
    property bool alignLeft: false

    font.pixelSize: 14
    focusPolicy: Qt.TabFocus
    implicitWidth: Math.max(36, contentItem.implicitWidth + (outlined ? 30 : 16))
    implicitHeight: 36
    padding: 0
    opacity: enabled ? 1 : .34
    Accessible.name: hint
    ToolTip.text: hint
    ToolTip.delay: 600
    ToolTip.visible: hovered && hint !== text

    background: Rectangle {
        color: control.down ? "#35ffffff" : control.hovered ? "#22ffffff" : control.outlined ? "#12ffffff" : "transparent"
        radius: control.round ? height / 2 : 9
        border.color: control.visualFocus ? "#91bdff" : "#29ffffff"
        border.width: control.visualFocus ? 2 : control.outlined ? 1 : 0
    }

    contentItem: Item {
        implicitWidth: row.implicitWidth
        Row {
            id: row
            x: control.alignLeft ? 12 : Math.round((parent.width - width) / 2)
            anchors.verticalCenter: parent.verticalCenter
            spacing: 9

            Image {
                anchors.verticalCenter: parent.verticalCenter
                visible: control.glyph !== ""
                source: visible ? "icons/" + control.glyph + ".svg" : ""
                sourceSize: Qt.size(control.glyphSize, control.glyphSize)
            }
            Text {
                visible: text !== ""
                anchors.verticalCenter: parent.verticalCenter
                width: Math.min(implicitWidth, control.labelLimit)
                color: "#fafafa"
                font: control.font
                textFormat: Text.PlainText
                elide: Text.ElideRight
                text: control.text
            }
            Image {
                visible: control.dropdown
                anchors.verticalCenter: parent.verticalCenter
                source: "icons/down.svg"
                opacity: .7
                sourceSize: Qt.size(15, 15)
            }
        }
    }

    HoverHandler {
        cursorShape: Qt.PointingHandCursor
    }
}
