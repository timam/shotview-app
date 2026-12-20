import QtQuick
import QtQuick.Controls.Basic

Button {
    id: control

    property string glyph
    property string hint: text
    property string keyLabel
    property real hintOffset: 0
    property bool outlined: false
    property bool round: false
    property bool dropdown: false
    property int glyphSize: 20
    property int labelLimit: 400
    property bool alignLeft: false
    property color labelColor: "#fafafa"

    font.pixelSize: 14
    focusPolicy: Qt.TabFocus
    implicitWidth: Math.max(36, contentItem.implicitWidth + (outlined ? 30 : 16))
    implicitHeight: 36
    padding: 0
    opacity: enabled ? 1 : .34
    Accessible.name: keyLabel ? hint + " (" + keyLabel + ")" : hint

    ToolTip {
        y: -implicitHeight - control.hintOffset - 6
        visible: control.enabled && control.visible && control.hovered && !control.down && control.hint !== control.text
        delay: 600
        padding: 5
        horizontalPadding: 9
        text: control.hint
        background: Rectangle {
            objectName: "hintBubble"
            radius: 9
            color: "#f2222328"
            border.color: "#32ffffff"
        }
        contentItem: Row {
            spacing: 8
            Text {
                anchors.verticalCenter: parent.verticalCenter
                text: control.hint
                color: "#fafafa"
                font.pixelSize: 12
                font.weight: Font.Medium
            }
            Rectangle {
                visible: control.keyLabel !== ""
                width: Math.max(18, key.implicitWidth + 9)
                height: 18
                radius: 5
                color: "#1fffffff"
                Text {
                    id: key
                    anchors.centerIn: parent
                    text: control.keyLabel
                    color: "#dcffffff"
                    font.pixelSize: 11
                }
            }
        }
    }

    background: Rectangle {
        color: control.down ? "#43ffffff" : control.hovered ? "#29ffffff" : control.outlined ? "#19ffffff" : "transparent"
        radius: control.round ? height / 2 : 9
        border.color: control.visualFocus ? "#91bdff" : control.round ? "#40ffffff" : "#29ffffff"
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
                color: control.labelColor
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
