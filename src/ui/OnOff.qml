pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls.Basic

Control {
    id: toggle
    required property bool checked
    signal toggled(bool checked)

    implicitWidth: 98
    implicitHeight: 32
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
        radius: 2
        color: "#10ffffff"
        border.color: toggle.activeFocus ? "#ffc985" : "#17ffffff"
    }
    contentItem: Row {
        Repeater {
            model: [qsTr("Off"), qsTr("On")]
            delegate: Rectangle {
                required property int index
                required property string modelData
                readonly property bool selected: (index === 1) === toggle.checked
                width: toggle.width / 2
                height: toggle.height
                radius: 2
                color: selected ? "#ffc985" : "transparent"

                Text {
                    anchors.centerIn: parent
                    text: parent.modelData
                    color: parent.selected ? "#1c140a" : "white"
                    font.pixelSize: 13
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
