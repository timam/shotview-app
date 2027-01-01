pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls.Basic

MenuBar {
    id: bar
    required property var viewer
    required property var viewport
    readonly property var session: viewer.session
    readonly property bool available: !viewer.modalOpen
    readonly property bool viewing: available && viewer.hasPhoto && !viewer.grid

    readonly property var application: Qt.application
    readonly property bool navigating: viewing && !viewer.zoomed

    function owns(key: int, modifiers: int): bool {
        if (key === Qt.Key_R && modifiers === Qt.ShiftModifier)
            return rotateLeft.enabled;
        if (key === Qt.Key_E)
            return modifiers === Qt.ShiftModifier ? otherApp.enabled : usualApp.enabled;
        // These glyphs can require Shift, depending on the keyboard layout.
        if (modifiers === Qt.ShiftModifier && key !== Qt.Key_Plus && key !== Qt.Key_Question)
            return false;
        switch (key) {
        case Qt.Key_G:
            return grid.enabled;
        case Qt.Key_F:
            return fit.enabled;
        case Qt.Key_0:
            return fitPhoto.enabled;
        case Qt.Key_1:
            return actual.enabled;
        case Qt.Key_Plus:
            return zoomIn.enabled;
        case Qt.Key_Minus:
            return zoomOut.enabled;
        case Qt.Key_T:
            return strip.enabled;
        case Qt.Key_Right:
            return next.enabled;
        case Qt.Key_Left:
            return previous.enabled;
        case Qt.Key_Home:
            return first.enabled;
        case Qt.Key_End:
            return last.enabled;
        case Qt.Key_Space:
            return play.enabled;
        case Qt.Key_R:
            return rotateRight.enabled;
        case Qt.Key_H:
            return favorite.enabled;
        case Qt.Key_I:
            return info.enabled;
        case Qt.Key_Question:
            return help.enabled;
        default:
            return false;
        }
    }

    component LessonAction: Action {
        required property int lesson
        enabled: bar.available && bar.viewer.tourReady
        onTriggered: bar.viewer.startLesson(lesson)
    }

    // The system owns the menus. Reserve no space in the overlay.
    height: 0

    Menu {
        id: file
        title: qsTr("File")
        Action {
            text: qsTr("Open Photo…")
            shortcut: StandardKey.Open
            enabled: bar.available
            onTriggered: bar.viewer.openPhoto()
        }
        Action {
            text: qsTr("Open Folder…")
            shortcut: "Ctrl+Shift+O"
            enabled: bar.available
            onTriggered: bar.viewer.openFolder()
        }
        Menu {
            id: recent
            title: qsTr("Recent Folders")
            enabled: bar.available && folders.count > 0
            Instantiator {
                id: folders
                model: bar.session.recentFolders
                delegate: MenuItem {
                    required property string modelData
                    text: modelData.replace(/&/g, "&&")
                    onTriggered: bar.session.openRecentFolder(modelData)
                }
                onObjectAdded: (index, item) => recent.insertItem(index, item)
                onObjectRemoved: (index, item) => recent.removeItem(item)
            }
            MenuSeparator {}
            Action {
                text: qsTr("Clear Menu")
                onTriggered: bar.session.clearRecentFolders()
            }
        }
        MenuSeparator {}
        Action {
            id: usualApp
            readonly property string app: bar.viewer.openIn?.usual.name ?? ""
            text: app ? qsTr("Open in %1").arg(app.replace(/&/g, "&&")) : qsTr("Open In…")
            shortcut: "E"
            enabled: bar.viewing && !!bar.viewer.openIn
            onTriggered: bar.viewer.openInUsual()
        }
        Action {
            id: otherApp
            text: qsTr("Open in Other App…")
            shortcut: "Shift+E"
            enabled: usualApp.enabled && usualApp.app !== ""
            onTriggered: bar.viewer.showApps()
        }
        Action {
            text: qsTr("Show in Finder")
            shortcut: "Ctrl+Shift+R"
            enabled: bar.available && bar.viewer.hasPhoto
            onTriggered: bar.session.revealInFileManager()
        }
        MenuSeparator {}
        Action {
            text: qsTr("Save Rotation")
            shortcut: StandardKey.Save
            enabled: bar.viewing && bar.session.canSave
            onTriggered: bar.session.save()
        }
        Action {
            text: qsTr("Move to Trash…")
            shortcut: "Ctrl+Backspace"
            enabled: bar.viewing && !!bar.session.imageSource && !bar.session.busy
            onTriggered: bar.viewer.askForTrash()
        }
        MenuSeparator {}
        Action {
            text: qsTr("Close Viewer")
            shortcut: StandardKey.Close
            enabled: bar.available
            onTriggered: bar.session.closeViewer()
        }
        Action {
            text: qsTr("Preferences…")
            shortcut: StandardKey.Preferences
            enabled: bar.available
            onTriggered: bar.viewer.showSettings()
        }
    }
    Menu {
        title: qsTr("Edit")
        Action {
            text: qsTr("Undo Move to Trash")
            shortcut: StandardKey.Undo
            enabled: bar.available && bar.session.canUndoTrash
            onTriggered: bar.session.undoTrash()
        }
        MenuSeparator {}
        Action {
            text: qsTr("Copy Photo")
            shortcut: StandardKey.Copy
            enabled: bar.viewing && !!bar.session.imageSource && !bar.session.busy
            onTriggered: bar.session.copyPhoto()
        }
        Action {
            text: qsTr("Copy File Path")
            shortcut: "Ctrl+Alt+C"
            enabled: bar.available && bar.viewer.hasPhoto
            onTriggered: bar.session.copyPath()
        }
    }
    Menu {
        title: qsTr("View")
        Action {
            id: grid
            text: bar.viewer.grid ? qsTr("Photo View") : qsTr("Grid View")
            shortcut: "G"
            enabled: bar.available && bar.viewer.hasPhoto
            onTriggered: bar.viewer.switchGrid()
        }
        Action {
            id: fit
            text: bar.viewer.fitToScreen ? qsTr("Fit Between Controls") : qsTr("Fit to Screen")
            shortcut: "F"
            enabled: bar.viewing && !bar.session.playing
            onTriggered: bar.viewer.toggleFit()
        }
        Action {
            id: fitPhoto
            text: qsTr("Fit Photo")
            shortcut: "0"
            enabled: bar.viewing
            onTriggered: bar.viewport.fit()
        }
        Action {
            id: actual
            text: qsTr("Actual Size")
            shortcut: "1"
            enabled: bar.viewing
            onTriggered: bar.viewport.actualSize()
        }
        Action {
            id: zoomIn
            text: qsTr("Zoom In")
            shortcut: "+"
            enabled: bar.viewing
            onTriggered: bar.viewport.zoomBy(1.25, bar.viewport.center)
        }
        Action {
            id: zoomOut
            text: qsTr("Zoom Out")
            shortcut: "-"
            enabled: bar.viewing
            onTriggered: bar.viewport.zoomBy(.8, bar.viewport.center)
        }
        MenuSeparator {}
        Action {
            id: strip
            text: bar.viewer.strip ? qsTr("Hide Filmstrip") : qsTr("Show Filmstrip")
            shortcut: "T"
            enabled: bar.viewing && !bar.viewer.shortWindow
            onTriggered: bar.viewer.strip = !bar.viewer.strip
        }
    }
    Menu {
        title: qsTr("Go")
        Action {
            id: next
            text: qsTr("Next Photo")
            shortcut: "Right"
            enabled: bar.navigating
            onTriggered: {
                bar.viewport.wake();
                bar.session.step(1);
            }
        }
        Action {
            id: previous
            text: qsTr("Previous Photo")
            shortcut: "Left"
            enabled: bar.navigating
            onTriggered: {
                bar.viewport.wake();
                bar.session.step(-1);
            }
        }
        Action {
            id: first
            text: qsTr("First Photo")
            shortcut: "Home"
            enabled: bar.navigating
            onTriggered: bar.session.select(0)
        }
        Action {
            id: last
            text: qsTr("Last Photo")
            shortcut: "End"
            enabled: bar.navigating
            onTriggered: bar.session.select(bar.session.count - 1)
        }
        MenuSeparator {}
        Action {
            text: bar.session.favoritesOnly ? qsTr("Browse Photos") : qsTr("Show Favorites")
            enabled: bar.available
            onTriggered: bar.session.toggleFavorites()
        }
        Action {
            id: play
            text: bar.session.playing ? qsTr("Pause Slideshow") : qsTr("Start Slideshow")
            shortcut: "Space"
            enabled: bar.viewing && bar.session.count > 1
            onTriggered: bar.session.togglePlay()
        }
    }
    Menu {
        title: qsTr("Photo")
        Action {
            id: rotateLeft
            text: qsTr("Rotate Left")
            shortcut: "Shift+R"
            enabled: bar.viewing
            onTriggered: bar.session.rotate(-90)
        }
        Action {
            id: rotateRight
            text: qsTr("Rotate Right")
            shortcut: "R"
            enabled: bar.viewing
            onTriggered: bar.session.rotate(90)
        }
        Action {
            id: favorite
            text: bar.session.favorite ? qsTr("Remove from Favorites") : qsTr("Add to Favorites")
            shortcut: "H"
            enabled: bar.viewing
            onTriggered: bar.session.toggleFavorite()
        }
        Action {
            text: qsTr("Switch RAW / %1").arg(bar.session.pair || "JPEG")
            enabled: bar.viewing && bar.session.pair !== ""
            onTriggered: bar.session.switchPair()
        }
        Action {
            id: info
            text: qsTr("Photo Information")
            shortcut: "I"
            enabled: bar.viewing
            onTriggered: bar.viewer.showInfo()
        }
    }
    Menu {
        id: windowMenu
        title: qsTr("Window")
        Action {
            text: qsTr("Minimize")
            shortcut: "Ctrl+M"
            enabled: bar.available
            onTriggered: bar.viewer.showMinimized()
        }
        Instantiator {
            model: bar.application.screens.length > 1 ? 1 : 0
            delegate: Menu {
                id: displays
                title: qsTr("Move to Display")
                enabled: bar.available
                Instantiator {
                    model: bar.application.screens
                    delegate: MenuItem {
                        required property var modelData
                        text: modelData.name.replace(/&/g, "&&")
                        onTriggered: bar.viewer.screen = modelData
                    }
                    onObjectAdded: (index, item) => displays.insertItem(index, item)
                    onObjectRemoved: (index, item) => displays.removeItem(item)
                }
            }
            onObjectAdded: (index, item) => windowMenu.insertMenu(index + 1, item)
            onObjectRemoved: (index, item) => windowMenu.removeMenu(item)
        }
    }
    Menu {
        title: qsTr("Help")
        Action {
            id: help
            text: qsTr("Keyboard Shortcuts")
            shortcut: "?"
            enabled: bar.available
            onTriggered: bar.viewer.showShortcuts()
        }
        Menu {
            title: qsTr("See How")
            enabled: bar.available && bar.viewer.tourReady
            LessonAction {
                lesson: 1
                text: qsTr("Drag a Photo In")
            }
            LessonAction {
                lesson: 2
                text: qsTr("Right-Click in Finder")
            }
            LessonAction {
                lesson: 3
                text: qsTr("Open from the Menu")
            }
            LessonAction {
                lesson: 4
                text: qsTr("Use the Arrows")
            }
            LessonAction {
                lesson: 5
                text: qsTr("Double-Click to Zoom")
            }
            LessonAction {
                lesson: 6
                text: qsTr("Make It Default")
            }
        }
        Action {
            text: qsTr("About ShotView")
            enabled: bar.available
            onTriggered: bar.viewer.showAbout()
        }
    }
}
