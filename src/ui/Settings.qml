pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

Popup {
    id: settings
    required property var session
    required property var defaultViewer
    property string section: "General"
    readonly property color gold: "#ffc985"
    readonly property color secondary: "#9effffff"

    objectName: "settings"
    anchors.centerIn: parent
    width: Math.min(760, parent.width - 24)
    height: Math.min(540, parent.height - 24)
    padding: 0
    modal: true
    dim: false
    focus: true
    closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutside
    onOpened: defaultViewer?.refresh()

    palette.window: "#18181a"
    palette.button: "#232325"
    palette.buttonText: "white"
    palette.text: "white"
    palette.highlight: gold
    palette.highlightedText: "#1c140a"

    // shortcut: solid translucent fill, until the cost of backdrop blur is measured.
    background: Rectangle {
        color: "#e6101012"
        border.color: "#17ffffff"
        radius: 4
    }

    component PanelButton: Button {
        id: button
        padding: 8
        leftPadding: 12
        rightPadding: 12
        background: Rectangle {
            radius: 2
            color: button.down ? "#25ffffff" : button.hovered ? "#19ffffff" : "#10ffffff"
            border.color: button.visualFocus ? settings.gold : "#17ffffff"
        }
        contentItem: Text {
            text: button.text
            color: button.enabled ? "white" : settings.secondary
            horizontalAlignment: Text.AlignHCenter
            verticalAlignment: Text.AlignVCenter
        }
    }

    component Choice: PanelButton {
        id: choice
        required property var choices
        signal chosen(int index)
        onClicked: choicesMenu.open()
        Menu {
            id: choicesMenu
            objectName: choice.objectName + "Menu"
            parent: choice
            x: choice.width - width
            y: choice.height
            width: Math.max(148, choice.width)
            popupType: Popup.Item
            background: Rectangle {
                radius: 2
                color: "#232325"
                border.color: "#17ffffff"
            }
            Instantiator {
                model: choice.choices
                delegate: MenuItem {
                    id: option
                    required property int index
                    required property string modelData
                    objectName: choice.objectName + "Option" + index
                    text: modelData
                    onTriggered: choice.chosen(index)
                    background: Rectangle {
                        radius: 2
                        color: option.highlighted ? settings.gold : "transparent"
                    }
                    contentItem: Text {
                        text: option.text
                        color: option.highlighted ? "#1c140a" : "white"
                        verticalAlignment: Text.AlignVCenter
                        leftPadding: 8
                    }
                }
                onObjectAdded: (index, item) => choicesMenu.insertItem(index, item)
                onObjectRemoved: (index, item) => choicesMenu.removeItem(item)
            }
        }
    }

    contentItem: RowLayout {
        spacing: 0

        Rectangle {
            Layout.preferredWidth: settings.width >= 630 ? 210 : 126
            Layout.fillHeight: true
            radius: 4
            color: "#09000000"

            ColumnLayout {
                anchors.fill: parent
                anchors.margins: settings.width >= 630 ? 18 : 10
                spacing: 5
                Text {
                    Layout.bottomMargin: 20
                    text: qsTr("Settings")
                    font.pixelSize: 18
                    font.weight: Font.DemiBold
                    color: "white"
                }
                Repeater {
                    model: [
                        {
                            key: "General",
                            title: qsTr("General")
                        },
                        {
                            key: "Browsing",
                            title: qsTr("Browsing")
                        },
                        {
                            key: "Viewing",
                            title: qsTr("Viewing")
                        },
                        {
                            key: "Slideshow",
                            title: qsTr("Slideshow")
                        }
                    ]
                    delegate: PanelButton {
                        id: sectionButton
                        required property var modelData
                        readonly property bool selected: settings.section === modelData.key
                        objectName: "settings" + modelData.key
                        Layout.fillWidth: true
                        text: modelData.title
                        Accessible.selected: selected
                        onClicked: settings.section = modelData.key
                        background: Rectangle {
                            radius: 2
                            color: sectionButton.selected ? "#26ffc985" : sectionButton.hovered ? "#10ffffff" : "transparent"
                            border.color: sectionButton.visualFocus ? settings.gold : "transparent"
                        }
                        contentItem: Text {
                            text: sectionButton.text
                            color: sectionButton.selected ? settings.gold : "white"
                            font.pixelSize: 14
                            verticalAlignment: Text.AlignVCenter
                        }
                    }
                }
                Item {
                    Layout.fillHeight: true
                }
                Text {
                    Layout.fillWidth: true
                    text: qsTr("Changes apply right away.")
                    color: settings.secondary
                    wrapMode: Text.WordWrap
                }
                Text {
                    text: qsTr("Esc closes.")
                    color: settings.secondary
                }
            }
        }
        Rectangle {
            Layout.fillHeight: true
            implicitWidth: 1
            color: "#14ffffff"
        }
        ColumnLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.margins: settings.width >= 630 ? 28 : 14
            spacing: 8

            RowLayout {
                Layout.fillWidth: true
                Text {
                    objectName: "settingsHeading"
                    Layout.fillWidth: true
                    color: "white"
                    font.pixelSize: 28
                    font.weight: Font.DemiBold
                    text: ({
                            "General": qsTr("General"),
                            "Browsing": qsTr("Browsing"),
                            "Viewing": qsTr("Viewing"),
                            "Slideshow": qsTr("Slideshow")
                        })[settings.section] ?? ""
                    Accessible.role: Accessible.Heading
                }
                PanelButton {
                    objectName: "settingsClose"
                    text: "×"
                    Accessible.name: qsTr("Close Settings")
                    onClicked: settings.close()
                }
            }
            Text {
                Layout.fillWidth: true
                Layout.bottomMargin: 12
                color: settings.secondary
                wrapMode: Text.WordWrap
                text: ({
                        "General": qsTr("Default viewer, startup and Trash."),
                        "Browsing": qsTr("The order of photos and how you move between them."),
                        "Viewing": qsTr("How photos and controls appear."),
                        "Slideshow": qsTr("Timing and order of slides. To repeat a slideshow, turn on Loop back in Browsing.")
                    })[settings.section] ?? ""
            }
            ScrollView {
                id: scroll
                Layout.fillWidth: true
                Layout.fillHeight: true
                clip: true
                contentWidth: availableWidth

                ColumnLayout {
                    width: scroll.availableWidth
                    spacing: 0

                    SettingsRow {
                        visible: settings.section === "General" && !!settings.defaultViewer
                        label: qsTr("Open photos with ShotView")
                        hint: settings.defaultViewer?.status ?? ""
                        Choice {
                            objectName: "makeDefault"
                            text: qsTr("Make Default")
                            choices: settings.defaultViewer?.formats ?? []
                            enabled: choices.length > 0 && !settings.defaultViewer?.busy
                            onChosen: index => settings.defaultViewer.makeDefault(choices[index])
                        }
                    }
                    SettingsRow {
                        visible: settings.section === "General"
                        label: qsTr("Reopen last folder")
                        hint: qsTr("Opening ShotView on its own shows where you left off.")
                        OnOff {
                            Accessible.name: qsTr("Reopen last folder")
                            checked: settings.session.reopenLastFolder
                            onToggled: value => settings.session.reopenLastFolder = value
                        }
                    }
                    SettingsRow {
                        visible: settings.section === "General"
                        label: qsTr("Ask before moving to Trash")
                        OnOff {
                            Accessible.name: qsTr("Ask before moving to Trash")
                            checked: settings.session.confirmTrash
                            onToggled: value => settings.session.confirmTrash = value
                        }
                    }
                    SettingsRow {
                        visible: settings.section === "Browsing"
                        label: qsTr("Sort photos by")
                        Choice {
                            Accessible.name: qsTr("Sort photos by")
                            choices: [qsTr("File name"), qsTr("Newest first"), qsTr("Oldest first")]
                            text: choices[settings.session.sortMode] + " ▾"
                            onChosen: index => settings.session.sortMode = index
                        }
                    }
                    SettingsRow {
                        visible: settings.section === "Browsing"
                        label: qsTr("Group RAW and JPEG")
                        hint: qsTr("Shows matching RAW and JPEG files as one photo.")
                        OnOff {
                            Accessible.name: qsTr("Group RAW and JPEG")
                            checked: settings.session.groupRaw
                            onToggled: value => settings.session.groupRaw = value
                        }
                    }
                    SettingsRow {
                        visible: settings.section === "Browsing"
                        label: qsTr("Loop back to the first photo")
                        hint: qsTr("After the last photo, the next one is the first. Slideshows loop too.")
                        OnOff {
                            objectName: "settingsLoop"
                            Accessible.name: qsTr("Loop back to the first photo")
                            checked: settings.session.loop
                            onToggled: value => settings.session.loop = value
                        }
                    }
                    SettingsRow {
                        visible: settings.section === "Browsing"
                        label: qsTr("Scroll to change photos")
                        hint: qsTr("When off, scrolling zooms. Pinch always zooms.")
                        OnOff {
                            Accessible.name: qsTr("Scroll to change photos")
                            checked: settings.session.scrollChangesPhoto
                            onToggled: value => settings.session.scrollChangesPhoto = value
                        }
                    }
                    SettingsRow {
                        visible: settings.section === "Viewing"
                        label: qsTr("Dim the desktop")
                        hint: qsTr("Other displays stay as they are.")
                        Slider {
                            id: dim
                            objectName: "settingsDim"
                            implicitWidth: Math.min(140, settings.width / 5)
                            from: 0
                            to: 100
                            stepSize: 1
                            value: settings.session.dim
                            Accessible.name: qsTr("Dim the desktop")
                            onMoved: settings.session.dim = value
                            background: Rectangle {
                                x: dim.leftPadding
                                y: dim.height / 2 - height / 2
                                width: dim.availableWidth
                                height: 4
                                radius: 2
                                color: "#30ffffff"
                                Rectangle {
                                    width: parent.width * dim.visualPosition
                                    height: parent.height
                                    radius: 2
                                    color: settings.gold
                                }
                            }
                            handle: Rectangle {
                                x: dim.leftPadding + dim.visualPosition * (dim.availableWidth - width)
                                y: dim.height / 2 - height / 2
                                implicitWidth: 12
                                implicitHeight: 16
                                radius: 2
                                color: settings.gold
                                border.color: dim.visualFocus ? "white" : "transparent"
                            }
                        }
                        Text {
                            Layout.minimumWidth: 34
                            text: qsTr("%1%").arg(settings.session.dim)
                            color: settings.gold
                        }
                    }
                    SettingsRow {
                        visible: settings.section === "Viewing"
                        label: qsTr("Hide controls after")
                        Choice {
                            readonly property list<int> seconds: [1, 2, 3, 5, 10]
                            Accessible.name: qsTr("Hide controls after")
                            choices: seconds.map(value => value === 1 ? qsTr("1 second") : qsTr("%1 seconds").arg(value))
                            text: choices[seconds.indexOf(settings.session.hideControlsAfter)] + " ▾"
                            onChosen: index => settings.session.hideControlsAfter = seconds[index]
                        }
                    }
                    SettingsRow {
                        visible: settings.section === "Viewing"
                        label: qsTr("Show filmstrip on open")
                        hint: qsTr("T shows or hides it any time.")
                        OnOff {
                            Accessible.name: qsTr("Show filmstrip on open")
                            checked: settings.session.filmstripOnOpen
                            onToggled: value => settings.session.filmstripOnOpen = value
                        }
                    }
                    SettingsRow {
                        visible: settings.section === "Slideshow"
                        label: qsTr("Each photo for")
                        PanelButton {
                            text: "−"
                            Accessible.name: qsTr("Decrease slide interval")
                            enabled: settings.session.interval > 1
                            onClicked: settings.session.interval--
                        }
                        Text {
                            text: qsTr("%1 sec").arg(settings.session.interval)
                            color: settings.gold
                        }
                        PanelButton {
                            text: "+"
                            Accessible.name: qsTr("Increase slide interval")
                            enabled: settings.session.interval < 3600
                            onClicked: settings.session.interval++
                        }
                    }
                    SettingsRow {
                        visible: settings.section === "Slideshow"
                        label: qsTr("Shuffle")
                        hint: qsTr("Random order.")
                        OnOff {
                            Accessible.name: qsTr("Shuffle")
                            checked: settings.session.shuffle
                            onToggled: value => settings.session.shuffle = value
                        }
                    }
                }
            }
        }
    }
}
