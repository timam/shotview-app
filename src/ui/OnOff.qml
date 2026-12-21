pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls.Basic

Control {
    id: toggle
    required property bool checked
    signal toggled(bool checked)

    padding: 2
    focusPolicy: Qt.StrongFocus
    Accessible.role: Accessible.CheckBox
    Accessible.checkable: true
    Accessible.checked: checked
    Accessible.onPressAction: toggled(!checked)
    Accessible.onToggleAction: toggled(!checked)
    Keys.onSpacePressed: event => {
        if (!event.isAutoRepeat)
            toggled(!checked);
    }

    background: Rectangle {
        radius: 3
        color: "#1affffff"
        border.color: toggle.visualFocus ? "#ffc985" : "transparent"
    }
    contentItem: Row {
        Repeater {
            model: [qsTr("Off"), qsTr("On")]
            delegate: Rectangle {
                required property int index
                required property string modelData
                readonly property bool selected: (index === 1) === toggle.checked
                width: 42
                height: 24
                radius: 2
                // Only On is gold; a selected Off stays gray so off never reads as on.
                color: !selected ? "transparent" : index === 1 ? "#ffc985" : "#40ffffff"

                Text {
                    anchors.centerIn: parent
                    text: parent.modelData
                    color: !parent.selected ? "#b3ffffff" : parent.index === 1 ? "#1c140a" : "white"
                    font.pixelSize: 12
                    font.weight: parent.selected ? Font.Bold : Font.Medium
                }
                TapHandler {
                    onTapped: {
                        toggle.forceActiveFocus();
                        toggle.toggled(parent.index === 1);
                    }
                }
            }
        }
    }
}
