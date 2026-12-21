import QtQuick
import QtQuick.Layouts

ColumnLayout {
    id: row
    required property string label
    property string hint: ""
    default property alias control: content.data

    Layout.fillWidth: true
    spacing: 0

    data: [
        RowLayout {
            Layout.fillWidth: true
            Layout.topMargin: 14
            Layout.bottomMargin: 14
            spacing: 16

            ColumnLayout {
                Layout.fillWidth: true
                spacing: 5

                Text {
                    Layout.fillWidth: true
                    text: row.label
                    color: "white"
                    font.pixelSize: 15
                    wrapMode: Text.WordWrap
                }
                Text {
                    Layout.fillWidth: true
                    visible: text !== ""
                    text: row.hint
                    color: "#9effffff"
                    font.pointSize: 9.375
                    wrapMode: Text.WordWrap
                }
            }
            RowLayout {
                id: content
            }
        },
        Rectangle {
            Layout.fillWidth: true
            implicitHeight: 1
            color: "#14ffffff"
        }
    ]
}
