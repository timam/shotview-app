import QtQuick
import QtQuick.Layouts

ColumnLayout {
    id: row
    required property string label
    property string hint: ""
    // The first row of a section has no divider above it.
    property bool first: false
    default property alias control: content.data

    Layout.fillWidth: true
    spacing: 0

    data: [
        Rectangle {
            Layout.fillWidth: true
            implicitHeight: 1
            visible: !row.first
            color: "#14ffffff"
        },
        RowLayout {
            Layout.fillWidth: true
            Layout.topMargin: 16
            Layout.bottomMargin: 16
            spacing: 24

            ColumnLayout {
                Layout.fillWidth: true
                spacing: 3

                Text {
                    Layout.fillWidth: true
                    text: row.label
                    color: "#f4f4f5"
                    font.pixelSize: 15
                    wrapMode: Text.WordWrap
                }
                Text {
                    Layout.fillWidth: true
                    visible: text !== ""
                    text: row.hint
                    color: "#9effffff"
                    font.pixelSize: 12
                    lineHeight: 1.4
                    wrapMode: Text.WordWrap
                }
            }
            RowLayout {
                id: content
                spacing: 8
            }
        }
    ]
}
