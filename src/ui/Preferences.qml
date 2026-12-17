import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

ApplicationWindow {
    id: preferences

    required property var session

    title: qsTr("VShot Preferences")
    flags: Qt.Dialog
    modality: Qt.WindowModal
    minimumWidth: form.implicitWidth + 48
    minimumHeight: form.implicitHeight + 48
    width: minimumWidth
    height: minimumHeight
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
        Button {
            Layout.columnSpan: 2
            Layout.alignment: Qt.AlignRight
            text: qsTr("Done")
            onClicked: preferences.close()
        }
    }
}
