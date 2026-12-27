pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls.Basic

// The apps that can open the photo, lit by it like the filmstrip. Typing finds one.
Popup {
    id: panel

    // The current photo's apps, the likely ones first, and the ID of the usual one.
    required property var apps
    required property string usual
    required property string thumbnail
    required property real room
    required property bool animate
    readonly property string typeface: Qt.platform.os === "osx" ? "Avenir Next" : "Segoe UI"
    property string typed
    readonly property var rows: apps.filter(app => {
        const words = app.name.toLowerCase().split(" ");
        return words.some((word, at) => words.slice(at).join(" ").startsWith(typed));
    })

    signal picked(id: string)
    signal preferred(id: string)
    signal otherRequested

    // The keyboard's place. The pointer lights rows without moving it.
    property int at: -1

    width: 276
    padding: 1
    modal: true
    dim: false
    focus: true
    popupType: Popup.Item
    onAboutToShow: {
        typed = "";
        at = -1;
        content.forceActiveFocus();
    }
    enter: Transition {
        NumberAnimation {
            property: "opacity"
            from: 0
            to: 1
            duration: panel.animate ? 160 : 0
        }
    }
    exit: Transition {
        NumberAnimation {
            property: "opacity"
            to: 0
            duration: panel.animate ? 100 : 0
        }
    }
    background: PhotoBack {
        photo: panel.visible ? panel.thumbnail : ""
        stride: width
        slot: 0
        slots: 1
        Rectangle {
            anchors.fill: parent
            color: "#8c090a0d"
            border.color: "#33ffffff"
        }
    }

    component Name: Text {
        color: "white"
        textFormat: Text.PlainText
        elide: Text.ElideRight
        verticalAlignment: Text.AlignVCenter
        font.family: panel.typeface
        font.pixelSize: 11
        font.weight: Font.Medium
        font.letterSpacing: 1
    }

    component Choice: AbstractButton {
        id: choice
        focusPolicy: Qt.TabFocus
        Keys.onReturnPressed: clicked()
        Keys.onEnterPressed: clicked()
        background: Rectangle {
            color: "transparent"
            border.color: "white"
            border.width: choice.visualFocus ? 1 : 0
        }
        HoverHandler {
            cursorShape: Qt.PointingHandCursor
        }
    }

    contentItem: Column {
        id: content
        focus: true
        topPadding: 5
        Keys.onPressed: event => {
            const step = event.key === Qt.Key_Down ? 1 : event.key === Qt.Key_Up ? -1 : 0;
            if (step) {
                panel.at = Math.max(0, Math.min(panel.rows.length - 1, panel.at + step));
                list.positionViewAtIndex(panel.at, ListView.Contain);
            } else if (event.key === Qt.Key_Return || event.key === Qt.Key_Enter) {
                const id = panel.at >= 0 ? panel.rows[panel.at]?.id : panel.typed ? panel.rows[0]?.id : panel.usual;
                if (id)
                    panel.picked(id);
            } else if (event.key === Qt.Key_Backspace) {
                panel.typed = panel.typed.slice(0, -1);
                panel.at = -1;
            } else if (event.text >= " " && event.text !== "\x7f" && !(event.modifiers & (Qt.ControlModifier | Qt.MetaModifier | Qt.AltModifier))) {
                panel.typed = (panel.typed + event.text.toLowerCase()).replace(/^ +/, "");
                panel.at = -1;
            } else {
                return;
            }
            event.accepted = true;
        }

        Name {
            visible: panel.typed !== ""
            leftPadding: 12
            height: 24
            width: parent.width
            text: panel.typed.toUpperCase()
        }
        ListView {
            id: list
            width: parent.width
            height: Math.min(contentHeight, 400, Math.max(80, panel.room - 60))
            clip: true
            boundsBehavior: Flickable.StopAtBounds
            keyNavigationEnabled: false
            model: panel.rows
            Accessible.role: Accessible.List
            Accessible.name: qsTr("Open in")
            delegate: Item {
                id: row
                required property int index
                required property var modelData
                readonly property bool usual: modelData.id === panel.usual
                // A little air between the photo apps and the rest.
                readonly property int gap: !modelData.likely && index > 0 && panel.rows[index - 1]?.likely ? 8 : 0
                readonly property bool lit: pointer.hovered || index === panel.at

                width: list.width
                height: (modelData.likely ? 40 : 24) + gap

                Rectangle {
                    anchors.fill: parent
                    anchors.topMargin: row.gap
                    color: row.lit ? "#1fffffff" : "transparent"
                    HoverHandler {
                        id: pointer
                    }
                    Choice {
                        objectName: "openIn" + row.index
                        anchors.fill: parent
                        anchors.rightMargin: dot.visible ? dot.width : 0
                        opacity: row.modelData.likely || row.lit || visualFocus ? 1 : .66
                        Accessible.name: qsTr("Open in %1").arg(row.modelData.name)
                        onClicked: panel.picked(row.modelData.id)
                        contentItem: Item {
                            Image {
                                id: frame
                                visible: row.modelData.likely
                                x: 12
                                anchors.verticalCenter: parent.verticalCenter
                                width: 48
                                height: 32
                                source: visible ? panel.thumbnail : ""
                                asynchronous: true
                                fillMode: Image.PreserveAspectCrop
                                clip: true
                                Rectangle {
                                    anchors.fill: parent
                                    color: "#8c000000"
                                    border.color: row.usual ? "white" : "#26ffffff"
                                }
                                Image {
                                    anchors.centerIn: parent
                                    source: frame.visible ? "image://apps/" + row.modelData.id : ""
                                    sourceSize: Qt.size(20, 20)
                                    asynchronous: true
                                }
                            }
                            Name {
                                x: 72
                                width: parent.width - x - 8
                                height: parent.height
                                text: row.modelData.name.toUpperCase()
                            }
                        }
                    }
                    Choice {
                        id: dot
                        objectName: "openInDot" + row.index
                        visible: panel.usual !== ""
                        anchors.right: parent.right
                        width: 34
                        height: parent.height
                        Accessible.role: Accessible.RadioButton
                        Accessible.name: qsTr("Always use %1").arg(row.modelData.name)
                        Accessible.checked: row.usual
                        onClicked: panel.preferred(row.modelData.id)
                        contentItem: Item {
                            Rectangle {
                                anchors.centerIn: parent
                                width: 6
                                height: 6
                                radius: 3
                                color: row.usual ? "white" : "transparent"
                                border.color: "white"
                                opacity: row.usual || dot.hovered || dot.visualFocus ? 1 : row.lit ? .7 : 0
                            }
                        }
                    }
                }
            }
        }
        Item {
            width: parent.width
            height: 38
            Rectangle {
                y: 5
                width: parent.width
                height: 1
                color: "#1fffffff"
            }
            Choice {
                id: other
                objectName: "openInOther"
                y: 6
                width: parent.width
                height: 32
                opacity: hovered || visualFocus ? 1 : .66
                Accessible.name: qsTr("Other app")
                onClicked: panel.otherRequested()
                contentItem: Name {
                    leftPadding: 72
                    text: qsTr("OTHER APP")
                }
            }
        }
    }
}
