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
                color: selected ? "#ffc985" : "transparent"

                Text {
                    anchors.centerIn: parent
                    text: parent.modelData
                    color: parent.selected ? "#1c140a" : "#b3ffffff"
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
