pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import QtQuick.Shapes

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

    background: Rectangle {
        color: "#e6101012"
        border.color: "#17ffffff"
        radius: 4
    }

    component PanelButton: Button {
        id: button
        property bool accent: false
        property bool chevron: false
        implicitHeight: 32
        padding: 0
        leftPadding: accent ? 16 : 14
        rightPadding: chevron ? 12 : leftPadding
        font.pixelSize: 13
        font.weight: accent ? Font.DemiBold : Font.Normal
        background: Rectangle {
            radius: 2
            color: button.accent ? (button.down ? "#26ffc985" : button.hovered ? "#14ffc985" : "transparent") : button.down ? "#33ffffff" : button.hovered ? "#26ffffff" : "#1affffff"
            border.color: button.visualFocus ? (button.accent ? "white" : settings.gold) : button.accent ? "#8cffc985" : "transparent"
        }
        contentItem: Item {
            implicitWidth: label.implicitWidth
            implicitHeight: label.implicitHeight
            Row {
                id: label
                anchors.centerIn: parent
                spacing: 8
                Text {
                    anchors.verticalCenter: parent.verticalCenter
                    text: button.text
                    font: button.font
                    color: !button.enabled ? settings.secondary : button.accent ? settings.gold : "#f2f2f2"
                }
                Image {
                    visible: button.chevron
                    anchors.verticalCenter: parent.verticalCenter
                    source: "icons/down.svg"
                    sourceSize: Qt.size(12, 12)
                }
            }
        }
    }

    component Glyph: Item {
        id: glyph
        required property string path
        property color color: "white"
        implicitWidth: 18
        implicitHeight: 18
        Shape {
            width: 24
            height: 24
            scale: glyph.width / 24
            transformOrigin: Item.TopLeft
            preferredRendererType: Shape.CurveRenderer
            ShapePath {
                strokeColor: glyph.color
                strokeWidth: 1.7
                fillColor: "transparent"
                capStyle: ShapePath.RoundCap
                joinStyle: ShapePath.RoundJoin
                PathSvg {
                    path: glyph.path
                }
            }
        }
    }

    component Choice: PanelButton {
        id: choice
        chevron: !accent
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

        ColumnLayout {
            readonly property int inset: settings.width >= 630 ? 14 : 8
            Layout.preferredWidth: (settings.width >= 630 ? 210 : 140) - 2 * inset
            Layout.minimumWidth: Layout.preferredWidth
            Layout.fillHeight: true
            Layout.topMargin: 26
            Layout.bottomMargin: 26
            Layout.leftMargin: inset
            Layout.rightMargin: inset
            spacing: 4

            Text {
                Layout.leftMargin: 14
                Layout.bottomMargin: 14
                text: qsTr("PREFERENCES")
                color: settings.gold
                font.pixelSize: 12
                font.weight: Font.Bold
                font.letterSpacing: 1.7
            }
            Repeater {
                model: [
                    {
                        key: "General",
                        title: qsTr("General"),
                        icon: "M4 7h9M17 7h3M4 17h3M11 17h9M17 7a2 2 0 1 1-4 0a2 2 0 1 1 4 0M11 17a2 2 0 1 1-4 0a2 2 0 1 1 4 0"
                    },
                    {
                        key: "Browsing",
                        title: qsTr("Browsing"),
                        icon: "M5.5 4h4a1.5 1.5 0 0 1 1.5 1.5v4a1.5 1.5 0 0 1-1.5 1.5h-4a1.5 1.5 0 0 1-1.5-1.5v-4a1.5 1.5 0 0 1 1.5-1.5zM14.5 4h4a1.5 1.5 0 0 1 1.5 1.5v4a1.5 1.5 0 0 1-1.5 1.5h-4a1.5 1.5 0 0 1-1.5-1.5v-4a1.5 1.5 0 0 1 1.5-1.5zM5.5 13h4a1.5 1.5 0 0 1 1.5 1.5v4a1.5 1.5 0 0 1-1.5 1.5h-4a1.5 1.5 0 0 1-1.5-1.5v-4a1.5 1.5 0 0 1 1.5-1.5zM14.5 13h4a1.5 1.5 0 0 1 1.5 1.5v4a1.5 1.5 0 0 1-1.5 1.5h-4a1.5 1.5 0 0 1-1.5-1.5v-4a1.5 1.5 0 0 1 1.5-1.5z"
                    },
                    {
                        key: "Viewing",
                        title: qsTr("Viewing"),
                        icon: "M2.5 12s3.5-6.5 9.5-6.5S21.5 12 21.5 12s-3.5 6.5-9.5 6.5S2.5 12 2.5 12zM15 12a3 3 0 1 1-6 0a3 3 0 1 1 6 0"
                    },
                    {
                        key: "Slideshow",
                        title: qsTr("Slideshow"),
                        icon: "M5 5h14a2 2 0 0 1 2 2v10a2 2 0 0 1-2 2H5a2 2 0 0 1-2-2V7a2 2 0 0 1 2-2zM10 9.5v5l4.5-2.5z"
                    }
                ]
                delegate: Button {
                    id: sectionButton
                    required property var modelData
                    readonly property bool selected: settings.section === modelData.key
                    readonly property color ink: selected ? settings.gold : "#c7ffffff"
                    objectName: "settings" + modelData.key
                    Layout.fillWidth: true
                    implicitHeight: 40
                    leftPadding: 14
                    rightPadding: 14
                    text: modelData.title
                    font.pixelSize: 15
                    Accessible.selected: selected
                    onClicked: settings.section = modelData.key
                    background: Rectangle {
                        radius: 2
                        color: sectionButton.selected ? "#24ffc985" : sectionButton.hovered ? "#10ffffff" : "transparent"
                        border.color: sectionButton.visualFocus ? settings.gold : "transparent"
                    }
                    contentItem: Row {
                        spacing: 12
                        Glyph {
                            anchors.verticalCenter: parent.verticalCenter
                            path: sectionButton.modelData.icon
                            color: sectionButton.ink
                        }
                        Text {
                            anchors.verticalCenter: parent.verticalCenter
                            text: sectionButton.text
                            font: sectionButton.font
                            color: sectionButton.ink
                        }
                    }
                }
            }
            Item {
                Layout.fillHeight: true
            }
            Text {
                Layout.fillWidth: true
                Layout.leftMargin: 14
                text: qsTr("Changes apply right away.") + "\n" + qsTr("Esc closes.")
                color: "#8cffffff"
                font.pixelSize: 12
                lineHeight: 1.5
                wrapMode: Text.WordWrap
            }
        }
        Rectangle {
            Layout.fillHeight: true
            implicitWidth: 1
            color: "#12ffffff"
        }
        ColumnLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.topMargin: 24
            Layout.bottomMargin: 24
            Layout.leftMargin: settings.width >= 630 ? 36 : 16
            Layout.rightMargin: settings.width >= 630 ? 32 : 14
            spacing: 0

            RowLayout {
                Layout.fillWidth: true
                Layout.alignment: Qt.AlignTop
                Text {
                    objectName: "settingsHeading"
                    Layout.fillWidth: true
                    Layout.topMargin: 4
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
                Button {
                    id: closeSettings
                    objectName: "settingsClose"
                    Layout.alignment: Qt.AlignTop
                    implicitWidth: 32
                    implicitHeight: 32
                    padding: 0
                    text: "×"
                    font.pixelSize: 20
                    Accessible.name: qsTr("Close Preferences")
                    onClicked: settings.close()
                    background: Rectangle {
                        radius: 2
                        color: closeSettings.hovered ? "#1affffff" : "transparent"
                        border.color: closeSettings.visualFocus ? settings.gold : "transparent"
                    }
                    contentItem: Text {
                        text: closeSettings.text
                        font: closeSettings.font
                        color: closeSettings.hovered ? "white" : "#8cffffff"
                        horizontalAlignment: Text.AlignHCenter
                        verticalAlignment: Text.AlignVCenter
                    }
                }
            }
            Text {
                Layout.fillWidth: true
                Layout.topMargin: 6
                Layout.bottomMargin: 18
                color: settings.secondary
                font.pixelSize: 14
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
                        first: true
                        label: qsTr("Open photos with ShotView")
                        hint: settings.defaultViewer?.status ?? ""
                        Choice {
                            objectName: "makeDefault"
                            accent: true
                            text: qsTr("Make Default")
                            choices: settings.defaultViewer?.formats ?? []
                            enabled: choices.length > 0 && !settings.defaultViewer?.busy
                            onChosen: index => settings.defaultViewer.makeDefault(choices[index])
                        }
                    }
                    SettingsRow {
                        visible: settings.section === "General"
                        first: !settings.defaultViewer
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
                        first: true
                        label: qsTr("Sort photos by")
                        Choice {
                            Accessible.name: qsTr("Sort photos by")
                            choices: [qsTr("File name"), qsTr("Newest first"), qsTr("Oldest first")]
                            text: choices[settings.session.sortMode]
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
                        first: true
                        label: qsTr("Dim the desktop")
                        hint: qsTr("Other displays stay as they are.")
                        Slider {
                            id: dim
                            objectName: "settingsDim"
                            implicitWidth: Math.min(146, settings.width / 5)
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
                            Layout.preferredWidth: 34
                            Layout.leftMargin: 2
                            horizontalAlignment: Text.AlignRight
                            text: qsTr("%1%").arg(settings.session.dim)
                            color: settings.gold
                            font.pixelSize: 13
                            font.features: {
                                "tnum": 1
                            }
                        }
                    }
                    SettingsRow {
                        visible: settings.section === "Viewing"
                        label: qsTr("Hide controls after")
                        Choice {
                            readonly property list<int> seconds: [1, 2, 3, 5, 10]
                            Accessible.name: qsTr("Hide controls after")
                            choices: seconds.map(value => value === 1 ? qsTr("1 second") : qsTr("%1 seconds").arg(value))
                            text: choices[seconds.indexOf(settings.session.hideControlsAfter)]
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
                        visible: settings.section === "Viewing"
                        label: qsTr("Show file name")
                        hint: qsTr("Shows under the filmstrip.")
                        OnOff {
                            objectName: "settingsFileName"
                            Accessible.name: qsTr("Show file name")
                            checked: settings.session.showFileName
                            onToggled: value => settings.session.showFileName = value
                        }
                    }
                    SettingsRow {
                        visible: settings.section === "Slideshow"
                        first: true
                        label: qsTr("Each photo for")
                        PanelButton {
                            implicitWidth: 28
                            implicitHeight: 28
                            leftPadding: 0
                            text: "−"
                            font.pixelSize: 16
                            autoRepeat: true
                            Accessible.name: qsTr("Decrease slide interval")
                            enabled: settings.session.interval > 1
                            onClicked: settings.session.interval--
                        }
                        Text {
                            Layout.minimumWidth: 44
                            horizontalAlignment: Text.AlignHCenter
                            text: qsTr("%1 sec").arg(settings.session.interval)
                            color: "#f2f2f2"
                            font.pixelSize: 14
                        }
                        PanelButton {
                            implicitWidth: 28
                            implicitHeight: 28
                            leftPadding: 0
                            text: "+"
                            font.pixelSize: 16
                            autoRepeat: true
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
