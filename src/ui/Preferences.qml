import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

ApplicationWindow {
    id: preferences

    required property var session
    required property var defaultViewer

    title: qsTr("ShotView Preferences")
    flags: Qt.Dialog
    modality: Qt.WindowModal
    minimumWidth: form.implicitWidth + 48
    minimumHeight: form.implicitHeight + 48
    width: minimumWidth
    height: minimumHeight
    onVisibleChanged: {
        if (visible && defaultViewer) {
            defaultViewer.refresh();
            formatPicker.currentIndex = -1;
        }
    }
    Shortcut {
        sequence: "Escape"
        onActivated: preferences.close()
    }

    GridLayout {
        id: form
        anchors.centerIn: parent
        columns: 2
        columnSpacing: 16
        rowSpacing: 10

        Label {
            text: qsTr("Sort photos by")
        }
        ComboBox {
            model: [qsTr("File name"), qsTr("Newest first"), qsTr("Oldest first")]
            currentIndex: preferences.session.sortMode
            Accessible.name: qsTr("Sort photos by")
            onActivated: preferences.session.sortMode = currentIndex
        }
        CheckBox {
            Layout.columnSpan: 2
            text: qsTr("Group matching RAW and JPEG files")
            checked: preferences.session.groupRaw
            onToggled: preferences.session.groupRaw = checked
        }
        Label {
            text: qsTr("Slide interval (seconds)")
        }
        SpinBox {
            from: 1
            to: 3600
            value: preferences.session.interval
            Accessible.name: qsTr("Slide interval in seconds")
            onValueModified: preferences.session.interval = value
        }
        CheckBox {
            text: qsTr("Shuffle slides")
            checked: preferences.session.shuffle
            onToggled: preferences.session.shuffle = checked
        }
        CheckBox {
            text: qsTr("Repeat slideshow")
            checked: preferences.session.repeat
            onToggled: preferences.session.repeat = checked
        }
        ColumnLayout {
            Layout.columnSpan: 2
            Layout.fillWidth: true
            Layout.topMargin: 8
            visible: !!preferences.defaultViewer

            Label {
                text: qsTr("Default photo viewer")
                font.bold: true
            }
            Label {
                id: viewerStatus
                Layout.preferredWidth: 340
                Layout.fillWidth: true
                Layout.minimumHeight: fontMetrics.lineSpacing * 2
                wrapMode: Text.WordWrap
                text: {
                    if (formatPicker.currentIndex >= 0)
                        return qsTr("Open %1 photos with ShotView by default? macOS may ask you to confirm.").arg(formatPicker.currentText);
                    return preferences.defaultViewer?.status || qsTr("Choose a format for ShotView to open by default.");
                }

                FontMetrics {
                    id: fontMetrics
                    font: viewerStatus.font
                }
            }
            RowLayout {
                visible: formatPicker.count > 0
                enabled: !preferences.defaultViewer?.busy

                ComboBox {
                    id: formatPicker
                    objectName: "formatPicker"
                    Layout.fillWidth: true
                    model: preferences.defaultViewer?.formats ?? []
                    currentIndex: -1
                    onModelChanged: currentIndex = -1
                    displayText: currentIndex < 0 ? qsTr("Choose format…") : currentText
                    Accessible.name: qsTr("Photo format")
                }
                Button {
                    objectName: "makeDefault"
                    text: qsTr("Make Default")
                    enabled: formatPicker.currentIndex >= 0
                    onClicked: {
                        preferences.defaultViewer.makeDefault(formatPicker.currentText);
                        formatPicker.currentIndex = -1;
                    }
                }
            }
        }
        Button {
            Layout.columnSpan: 2
            Layout.alignment: Qt.AlignRight
            text: qsTr("Done")
            onClicked: preferences.close()
        }
    }
}
