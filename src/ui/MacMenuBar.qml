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

    // The system owns the menus. Reserve no space in the overlay.
    height: 0

    Menu {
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
            text: qsTr("Save Rotation")
            shortcut: StandardKey.Save
            enabled: bar.viewing && bar.session.canSave
            onTriggered: bar.session.save()
        }
        Action {
            text: qsTr("Move to Trash…")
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
            onTriggered: bar.viewer.showPreferences()
        }
    }
    Menu {
        title: qsTr("View")
        Action {
            text: bar.viewer.grid ? qsTr("Photo View") : qsTr("Grid View")
            enabled: bar.available && bar.viewer.hasPhoto
            onTriggered: bar.viewer.switchGrid()
        }
        Action {
            text: bar.viewer.fitToScreen ? qsTr("Fit Between Controls") : qsTr("Fit to Screen")
            enabled: bar.viewing && !bar.session.playing
            onTriggered: bar.viewer.toggleFit()
        }
        Action {
            text: qsTr("Fit Photo")
            enabled: bar.viewing
            onTriggered: bar.viewport.fit()
        }
        Action {
            text: qsTr("Actual Size")
            enabled: bar.viewing
            onTriggered: bar.viewport.actualSize()
        }
        MenuSeparator {}
        Action {
            text: bar.viewer.strip ? qsTr("Hide Filmstrip") : qsTr("Show Filmstrip")
            enabled: bar.viewing && !bar.viewer.shortWindow
            onTriggered: bar.viewer.strip = !bar.viewer.strip
        }
        Action {
            text: bar.session.favoritesOnly ? qsTr("Browse Photos") : qsTr("Show Favorites")
            enabled: bar.available
            onTriggered: bar.session.toggleFavorites()
        }
        MenuSeparator {}
        Action {
            text: bar.session.playing ? qsTr("Pause Slideshow") : qsTr("Start Slideshow")
            enabled: bar.viewing && bar.session.count > 1
            onTriggered: bar.session.togglePlay()
        }
    }
    Menu {
        title: qsTr("Photo")
        Action {
            text: qsTr("Rotate Left")
            enabled: bar.viewing
            onTriggered: bar.session.rotate(-90)
        }
        Action {
            text: qsTr("Rotate Right")
            enabled: bar.viewing
            onTriggered: bar.session.rotate(90)
        }
        MenuSeparator {}
        Action {
            text: bar.session.favorite ? qsTr("Remove from Favorites") : qsTr("Add to Favorites")
            enabled: bar.viewing
            onTriggered: bar.session.toggleFavorite()
        }
        Action {
            text: qsTr("Switch RAW / JPEG")
            enabled: bar.viewing && bar.session.paired
            onTriggered: bar.session.switchPair()
        }
        Action {
            text: qsTr("Photo Information")
            enabled: bar.viewing
            onTriggered: bar.viewer.showArticle(false)
        }
    }
    Menu {
        title: qsTr("Help")
        Action {
            text: qsTr("Keyboard Shortcuts")
            enabled: bar.available
            onTriggered: bar.viewer.showArticle(true)
        }
        Action {
            text: qsTr("About ShotView")
            enabled: bar.available
            onTriggered: bar.viewer.showAbout()
        }
    }
}
