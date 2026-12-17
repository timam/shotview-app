pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Dialogs as Dialogs
import VShot

ApplicationWindow {
    id: window

    required property var session
    readonly property bool nativeMenus: Qt.platform.os === "osx"
    readonly property string currentPath: session.path
    readonly property bool hasPhoto: currentPath !== ""
    readonly property bool zoomed: view.scale > view.fitScale
    property bool fitToScreen: false
    readonly property bool covering: zoomed || view.immersive
    readonly property bool compact: width <= 990
    readonly property bool narrow: width <= 740
    readonly property bool shortWindow: height <= 530
    readonly property int edge: narrow ? 14 : Math.max(18, Math.min(46, width * .0235))
    readonly property bool modalOpen: collections.visible || options.visible || article.visible || confirm.visible || files.visible || folders.visible || preferences.visible || about.visible
    readonly property string trashLabel: Qt.platform.os === "windows" ? qsTr("Move to Recycle Bin") : qsTr("Move to Trash")
    property bool grid: false
    property bool strip: true

    function pause() {
        if (session.playing)
            session.togglePlay();
    }

    function switchGrid() {
        pause();
        view.fit();
        grid = !grid;
        stage.forceActiveFocus();
    }

    function openPhoto() {
        pause();
        files.open();
    }

    function openFolder() {
        pause();
        folders.open();
    }

    function showPreferences() {
        pause();
        preferences.show();
    }

    function showAbout() {
        pause();
        about.open();
    }

    function toggleFit() {
        if (hasPhoto && !grid && !session.playing)
            fitToScreen = !fitToScreen;
    }

    function askForTrash() {
        if (!hasPhoto || !session.imageSource || session.busy || grid)
            return;
        pause();
        confirm.targetPath = currentPath;
        confirm.open();
    }

    function showArticle(help: bool) {
        pause();
        article.help = help;
        article.open();
    }

    minimumWidth: 440
    minimumHeight: 340
    width: 1200
    height: 800
    flags: Qt.Window | Qt.FramelessWindowHint | Qt.NoDropShadowWindowHint
    // Extend the photo and backdrop behind the camera housing. Only controls need an inset.
    topPadding: 0
    color: "transparent"
    title: "VShot"
    Component {
        id: macMenu
        MacMenuBar {
            viewer: window
            viewport: view
        }
    }
    Component.onCompleted: {
        if (nativeMenus)
            menuBar = macMenu.createObject(window);
    }
    onCurrentPathChanged: {
        if (!session.playing)
            view.fit();
        if (options.visible)
            options.close();
        if (confirm.visible)
            confirm.close();
    }
    onZoomedChanged: session.zoomed(zoomed)

    Connections {
        target: window.session
        function onViewerRequested() {
            window.grid = false;
            confirm.close();
            options.close();
            collections.close();
            article.close();
            view.fit();
            stage.forceActiveFocus();
        }
    }

    Viewport {
        id: view
        surface: Qt.size(stage.width, stage.height)
        source: window.session.imageSize
        rotation: window.session.rotation
        immersive: window.session.playing || window.fitToScreen
        filmstrip: window.strip
        nativeMenuInset: window.nativeMenus ? Math.max(12, stage.SafeArea.margins.top) : -1
        pinned: window.modalOpen || window.grid || !window.hasPhoto || topBar.held || dock.held
    }

    Dialogs.FileDialog {
        id: files
        title: qsTr("Open photo")
        onAccepted: {
            window.session.openUrl(selectedFile);
        }
    }

    Dialogs.FolderDialog {
        id: folders
        title: qsTr("Open folder")
        onAccepted: {
            window.session.openFolder(selectedFolder);
        }
    }

    Preferences {
        id: preferences
        session: window.session
    }

    Dialogs.MessageDialog {
        id: about
        title: qsTr("About VShot")
        text: "VShot"
        informativeText: qsTr("A desktop viewer for local photos.")
    }

    Shortcut {
        sequences: [StandardKey.Open]
        enabled: !window.nativeMenus && !window.modalOpen
        onActivated: window.openPhoto()
    }

    Shortcut {
        sequences: [StandardKey.Save]
        enabled: !window.nativeMenus && !window.modalOpen && !window.grid && window.session.canSave
        onActivated: window.session.save()
    }

    Shortcut {
        sequences: [StandardKey.Preferences]
        enabled: !window.nativeMenus && !window.modalOpen
        onActivated: window.showPreferences()
    }

    component Caption: Text {
        font.pixelSize: 14
        color: "#fafafa"
        textFormat: Text.PlainText
        elide: Text.ElideRight
    }

    component Divider: Item {
        height: 36
        width: 19
        Rectangle {
            anchors.centerIn: parent
            width: 1
            height: 20
            color: "#2bffffff"
        }
    }

    component Bar: ViewerOverlay {
        required property int side
        shown: view.controls === Viewport.All || view.controls === side
        animate: !window.session.reducedMotion && !window.zoomed
    }

    Rectangle {
        id: stage
        objectName: "photoStage"

        function overImage(x: real, y: real): bool {
            return photo.visible && photo.contains(photo.mapFromItem(stage, x, y));
        }

        anchors.fill: parent
        focus: true
        color: "#dc0d0e13"

        Keys.onPressed: event => {
            if (window.modalOpen || (event.modifiers & (Qt.ControlModifier | Qt.MetaModifier | Qt.AltModifier)))
                return;
            if (!window.zoomed || event.key === Qt.Key_Tab || event.key === Qt.Key_Backtab)
                view.wake();
            switch (event.key) {
            case Qt.Key_Escape:
                if (event.isAutoRepeat)
                    break;
                if (window.session.error)
                    window.session.clearError();
                else if (window.session.playing)
                    window.pause();
                else if (window.grid)
                    window.switchGrid();
                else
                    window.session.closeViewer();
                break;
            case Qt.Key_O:
                window.openPhoto();
                break;
            case Qt.Key_G:
                window.switchGrid();
                break;
            case Qt.Key_F:
                if (!event.isAutoRepeat)
                    window.toggleFit();
                break;
            case Qt.Key_Question:
                window.showArticle(true);
                break;
            case Qt.Key_Left:
                window.session.step(-1);
                break;
            case Qt.Key_Right:
                window.session.step(1);
                break;
            case Qt.Key_Return:
            case Qt.Key_Enter:
                if (window.grid)
                    window.switchGrid();
                break;
            default:
                if (window.grid || !window.hasPhoto)
                    return;
                switch (event.key) {
                case Qt.Key_Space:
                    if (!event.isAutoRepeat && window.session.count > 1)
                        window.session.togglePlay();
                    break;
                case Qt.Key_0:
                    view.fit();
                    break;
                case Qt.Key_1:
                    view.actualSize();
                    break;
                case Qt.Key_Minus:
                    view.zoomBy(.8, view.center);
                    break;
                case Qt.Key_Plus:
                case Qt.Key_Equal:
                    view.zoomBy(1.25, view.center);
                    break;
                case Qt.Key_R:
                    window.session.rotate(event.modifiers & Qt.ShiftModifier ? -90 : 90);
                    break;
                case Qt.Key_H:
                    window.session.toggleFavorite();
                    break;
                case Qt.Key_I:
                    window.showArticle(false);
                    break;
                case Qt.Key_T:
                    window.strip = !window.strip;
                    break;
                case Qt.Key_Delete:
                case Qt.Key_Backspace:
                    window.askForTrash();
                    break;
                default:
                    return;
                }
            }
            event.accepted = true;
        }

        HoverHandler {
            id: stageHover
            // Qt refreshes hover events during fades even when the pointer hasn't moved.
            readonly property point cursorPosition: point.position
            onCursorPositionChanged: {
                if (!panGesture.active && !pinch.active && !window.modalOpen && !window.grid)
                    view.pointerMoved(cursorPosition);
            }
        }

        Image {
            id: photo
            objectName: "mainPhoto"
            visible: !window.grid && window.hasPhoto && (status === Image.Ready || status === Image.Loading)
            retainWhileLoading: true
            cache: false
            source: window.session.imageSource
            width: Math.max(0, view.source.width * view.scale)
            height: Math.max(0, view.source.height * view.scale)
            x: view.center.x - width / 2
            y: view.center.y - height / 2
            rotation: view.rotation
            Accessible.role: Accessible.Graphic
            Accessible.name: window.session.fileName
        }

        Item {
            id: gestures
            anchors.fill: parent
            visible: !window.grid
            WheelHandler {
                target: null
                acceptedDevices: PointerDevice.Mouse | PointerDevice.TouchPad
                onWheel: event => {
                    if (!stage.overImage(event.x, event.y))
                        return;
                    const delta = event.pixelDelta.y || event.angleDelta.y;
                    view.zoomBy(Math.exp(.0025 * Math.max(-100, Math.min(100, delta))), Qt.point(event.x, event.y));
                }
            }
            PinchHandler {
                id: pinch
                target: null
                onScaleChanged: delta => view.zoomBy(delta, centroid.position)
            }
            DragHandler {
                id: panGesture
                target: null
                cursorShape: Qt.ClosedHandCursor
                onTranslationChanged: delta => view.panBy(delta)
                onActiveChanged: {
                    if (active)
                        return;
                    const dx = centroid.position.x - centroid.pressPosition.x;
                    const dy = centroid.position.y - centroid.pressPosition.y;
                    if (!window.zoomed && !pinch.active && Math.abs(dx) > Math.max(45, Math.abs(dy)))
                        window.session.step(-Math.sign(dx));
                }
            }
            TapHandler {
                property bool onPhoto: false
                onPressedChanged: {
                    if (pressed) {
                        stage.forceActiveFocus();
                        onPhoto = stage.overImage(point.position.x, point.position.y);
                    }
                }
                onTapped: (eventPoint, button) => {
                    if (!onPhoto && !stage.overImage(eventPoint.position.x, eventPoint.position.y))
                        window.session.closeViewer();
                    else if (!window.zoomed || point.device.type === PointerDevice.TouchScreen)
                        view.wake();
                }
                onDoubleTapped: (eventPoint, button) => {
                    if (onPhoto) {
                        if (window.zoomed || view.scale === 1)
                            view.fit();
                        else
                            view.zoomBy(1 / view.scale, eventPoint.position);
                    }
                }
            }
        }

        BusyIndicator {
            anchors.centerIn: parent
            running: window.session.busy && !photo.visible && !window.grid
        }

        Column {
            visible: !window.hasPhoto && !window.session.busy
            anchors.centerIn: parent
            spacing: 18
            Caption {
                anchors.horizontalCenter: parent.horizontalCenter
                font.pixelSize: 23
                text: window.session.favoritesOnly ? qsTr("No favorites yet") : qsTr("Open or drop a photo")
            }
            PhotoButton {
                anchors.horizontalCenter: parent.horizontalCenter
                outlined: true
                glyph: "open"
                text: window.session.favoritesOnly ? qsTr("Browse photos") : qsTr("Open photos")
                onClicked: window.session.favoritesOnly ? window.session.toggleFavorites() : window.openPhoto()
            }
        }

        GridView {
            id: library
            visible: window.grid && window.hasPhoto
            anchors.fill: parent
            anchors.topMargin: view.headerHeight
            anchors.leftMargin: window.edge
            anchors.rightMargin: window.edge
            clip: true
            model: visible ? window.session.photos : null
            currentIndex: model ? window.session.index : -1
            cellWidth: width / Math.max(1, Math.floor(width / 240))
            cellHeight: cellWidth / 1.44
            highlightMoveDuration: 0
            keyNavigationEnabled: false
            ScrollBar.vertical: ScrollBar {}
            delegate: Thumbnail {
                width: library.cellWidth
                height: library.cellHeight
                selected: index === window.session.index
                onClicked: {
                    window.session.select(index);
                    window.switchGrid();
                }
            }
        }
        Bar {
            id: topBar
            objectName: "viewerHeader"
            shown: !window.nativeMenus && (view.controls === Viewport.All || view.controls === side)
            readonly property real rowCenter: (height + stage.SafeArea.margins.top) / 2
            width: parent.width
            height: view.headerHeight
            side: Viewport.Top

            Rectangle {
                visible: window.covering
                width: parent.width
                height: parent.height * 1.6
                gradient: Gradient {
                    GradientStop {
                        position: 0
                        color: "#ae000000"
                    }
                    GradientStop {
                        position: 1
                        color: "transparent"
                    }
                }
            }

            Row {
                id: brand
                x: window.edge
                y: window.narrow && !window.shortWindow ? 10 : topBar.rowCenter - height / 2
                spacing: 9
                Image {
                    anchors.verticalCenter: parent.verticalCenter
                    sourceSize: Qt.size(33, 33)
                    source: "icons/mark.svg"
                }
                Caption {
                    anchors.verticalCenter: parent.verticalCenter
                    visible: !window.compact
                    text: "VShot"
                    font.pixelSize: 21
                    font.weight: Font.DemiBold
                    font.letterSpacing: -.8
                }
                Divider {
                    visible: !window.narrow
                }
                PhotoButton {
                    glyph: window.narrow ? "" : "folder"
                    glyphSize: 18
                    dropdown: true
                    text: window.session.favoritesOnly ? qsTr("Favorites") : window.session.folderName || qsTr("Photos")
                    labelLimit: window.narrow ? window.width - 268 : window.compact ? window.width * .16 : Math.min(window.width * .17, window.width * .31 - 205)
                    onClicked: collections.open()
                }
            }
            Row {
                anchors.horizontalCenter: parent.horizontalCenter
                y: window.narrow ? 62 : topBar.rowCenter - height / 2
                visible: !window.shortWindow && window.hasPhoto
                spacing: 14
                Caption {
                    width: Math.min(implicitWidth, window.width * (window.narrow ? .72 : .22))
                    text: window.session.fileName
                    font.weight: Font.Medium
                }
                Caption {
                    anchors.verticalCenter: parent.verticalCenter
                    text: (window.session.index + 1) + "  /  " + window.session.count
                    color: "#abffffff"
                    font.pixelSize: 13
                }
            }
            Row {
                anchors.right: parent.right
                anchors.rightMargin: window.edge - 9
                y: brand.y
                spacing: 4
                PhotoButton {
                    glyph: "open"
                    glyphSize: 18
                    width: window.compact ? 38 : implicitWidth
                    outlined: true
                    text: window.compact ? "" : qsTr("Open photos")
                    hint: qsTr("Open photos (O)")
                    onClicked: window.openPhoto()
                }
                Divider {
                    visible: !window.narrow
                }
                PhotoButton {
                    glyph: window.grid ? "image" : "grid"
                    hint: window.grid ? qsTr("Photo view (G)") : qsTr("Grid view (G)")
                    onClicked: window.switchGrid()
                }
                PhotoButton {
                    enabled: window.hasPhoto && !window.grid && !window.session.playing
                    glyph: window.fitToScreen ? "exit" : "full"
                    hint: window.fitToScreen ? qsTr("Fit between controls (F)") : qsTr("Fit to screen (F)")
                    onClicked: window.toggleFit()
                }
                PhotoButton {
                    glyph: "more"
                    hint: qsTr("More options")
                    onClicked: {
                        window.pause();
                        options.open();
                    }
                }
            }
        }

        Bar {
            id: dock
            readonly property bool tight: width < 560

            width: parent.width
            height: view.dockHeight
            anchors.bottom: parent.bottom
            side: Viewport.Bottom
            shown: !window.grid && window.hasPhoto && (view.controls === Viewport.All || view.controls === side)
            Accessible.role: Accessible.Grouping
            Accessible.name: qsTr("Photo controls")

            Rectangle {
                visible: window.covering
                width: parent.width
                height: parent.height * 1.45
                anchors.bottom: parent.bottom
                gradient: Gradient {
                    GradientStop {
                        position: 0
                        color: "transparent"
                    }
                    GradientStop {
                        position: 1
                        color: "#bc000000"
                    }
                }
            }

            Caption {
                id: photoCaption
                objectName: "photoCaption"
                visible: window.nativeMenus && !window.shortWindow
                x: window.narrow ? (dock.width - width - position.width - 12) / 2 : toolbar.x - width - 8
                y: window.narrow ? 0 : toolbar.y
                height: window.narrow ? 18 : toolbar.height
                width: Math.min(implicitWidth, window.narrow ? dock.width - position.width - 40 : toolbar.x - 24, 160)
                verticalAlignment: Text.AlignVCenter
                font.pixelSize: 12
                color: "#caffffff"
                elide: Text.ElideMiddle
                text: window.session.fileName
            }
            Caption {
                id: position
                objectName: "photoPosition"
                visible: photoCaption.visible
                x: window.narrow ? photoCaption.x + photoCaption.width + 12 : toolbar.x + toolbar.width + 8
                y: photoCaption.y
                height: photoCaption.height
                verticalAlignment: Text.AlignVCenter
                font.pixelSize: 12
                color: "#caffffff"
                text: (window.session.index + 1) + " / " + window.session.count
            }

            ListView {
                id: film
                y: photoCaption.visible && window.narrow ? photoCaption.height : 0
                objectName: "filmstrip"
                readonly property int tileWidth: 46
                readonly property int stride: tileWidth + spacing
                readonly property int neighbors: Math.min(5, Math.floor((dock.width - tileWidth - 28) / (2 * stride)))
                // The first movement can reveal a previously hidden strip.
                property real reveal: visible && dock.shown && stageHover.hovered && contains(mapFromItem(stage, stageHover.cursorPosition)) ? 1 : 0
                visible: window.strip && !window.shortWindow
                anchors.horizontalCenter: parent.horizontalCenter
                width: tileWidth + 2 * neighbors * stride
                height: 32
                spacing: 2
                Behavior on reveal {
                    enabled: !window.session.reducedMotion
                    NumberAnimation {
                        duration: 180
                        easing.type: Easing.OutCubic
                    }
                }
                // Keep the selection centered across grid and filmstrip visibility changes.
                model: window.session.photos
                currentIndex: window.session.index
                orientation: ListView.Horizontal
                cacheBuffer: 0
                interactive: false
                clip: true
                keyNavigationEnabled: false
                preferredHighlightBegin: (width - tileWidth) / 2
                preferredHighlightEnd: preferredHighlightBegin + tileWidth
                highlightRangeMode: ListView.StrictlyEnforceRange
                highlightMoveDuration: window.session.reducedMotion ? 0 : 180
                highlightMoveVelocity: -1
                Accessible.name: qsTr("Filmstrip")
                delegate: Thumbnail {
                    // Follow the moving center while keeping the click targets fixed.
                    readonly property real distance: Math.abs(x - film.contentX - film.preferredHighlightBegin) / film.stride
                    width: film.tileWidth
                    height: film.height
                    leftInset: Math.min(5.5, 2.5 * distance) + 2 * (1 - film.reveal)
                    rightInset: leftInset
                    topInset: leftInset
                    bottomInset: leftInset
                    small: true
                    hoverEnabled: true
                    opacity: selected || hovered ? 1 : .64 + .23 * film.reveal
                    selected: index === window.session.index
                    onClicked: window.session.select(index)
                }
                MouseArea {
                    property real travel: 0
                    anchors.fill: parent
                    acceptedButtons: Qt.NoButton
                    Timer {
                        id: cooldown
                        interval: 90
                    }
                    Timer {
                        id: reset
                        interval: 180
                        onTriggered: parent.travel = 0
                    }
                    onWheel: event => {
                        if (event.phase === Qt.ScrollMomentum || cooldown.running || panGesture.active || pinch.active)
                            return;
                        const pixels = event.pixelDelta;
                        const delta = pixels.x || pixels.y ? pixels : event.angleDelta;
                        const amount = Math.abs(delta.x) > Math.abs(delta.y) ? delta.x : delta.y;
                        travel = travel * amount < 0 ? amount : travel + amount;
                        reset.restart();
                        if (Math.abs(travel) >= 32) {
                            window.session.step(-Math.sign(travel));
                            cooldown.start();
                            travel = 0;
                        }
                    }
                }
            }

            Item {
                id: toolbar
                anchors.horizontalCenter: parent.horizontalCenter
                anchors.bottom: parent.bottom
                anchors.bottomMargin: 7
                width: transport.width + 2 * (zoomTools.width + (dock.tight ? 10 : 36))
                height: 36

                Row {
                    id: zoomTools
                    anchors.left: parent.left
                    anchors.leftMargin: dock.tight ? 4 : 12
                    anchors.verticalCenter: parent.verticalCenter
                    spacing: dock.tight ? 0 : 2
                    DockButton {
                        glyph: "minus"
                        hint: qsTr("Zoom out")
                        keyLabel: qsTr("−")
                        enabled: view.scale > Math.min(.1, view.fitScale)
                        onClicked: view.zoomBy(.8, view.center)
                    }
                    DockButton {
                        width: 46
                        font.pixelSize: 13
                        font.weight: Font.Medium
                        font.features: ({
                                "tnum": 1
                            })
                        text: Math.round(view.scale * 100) + "%"
                        hint: qsTr("Actual size")
                        keyLabel: qsTr("1")
                        onClicked: view.actualSize()
                    }
                    DockButton {
                        glyph: "plus"
                        hint: qsTr("Zoom in")
                        keyLabel: qsTr("+")
                        enabled: view.scale < 5
                        onClicked: view.zoomBy(1.25, view.center)
                    }
                    DockButton {
                        objectName: "fitButton"
                        glyph: "fit"
                        hint: qsTr("Fit to window")
                        keyLabel: qsTr("0")
                        onClicked: view.fit()
                    }
                }
                Divider {
                    visible: !dock.tight
                    anchors.verticalCenter: parent.verticalCenter
                    anchors.right: transport.left
                    anchors.rightMargin: 6
                }
                Row {
                    id: transport
                    anchors.centerIn: parent
                    spacing: dock.tight ? 0 : 3
                    StepButton {
                        direction: -1
                        glyphSize: 20
                        width: 36
                    }
                    DockButton {
                        objectName: "slideshowButton"
                        width: 36
                        glyph: window.session.playing ? "pause" : "play"
                        glyphSize: 17
                        outlined: true
                        enabled: window.session.count > 1
                        hint: window.session.playing ? qsTr("Pause slideshow") : qsTr("Start slideshow")
                        keyLabel: qsTr("Space")
                        onClicked: window.session.togglePlay()
                    }
                    StepButton {
                        direction: 1
                        glyphSize: 20
                        width: 36
                    }
                }
                Divider {
                    visible: !dock.tight
                    anchors.verticalCenter: parent.verticalCenter
                    anchors.left: transport.right
                    anchors.leftMargin: 6
                }
                Row {
                    anchors.right: parent.right
                    anchors.rightMargin: dock.tight ? 4 : 12
                    anchors.verticalCenter: parent.verticalCenter
                    spacing: dock.tight ? 2 : 5
                    DockButton {
                        glyph: "ccw"
                        hint: qsTr("Rotate left")
                        keyLabel: qsTr("Shift+R")
                        onClicked: window.session.rotate(-90)
                    }
                    DockButton {
                        glyph: "cw"
                        hint: qsTr("Rotate right")
                        keyLabel: qsTr("R")
                        onClicked: window.session.rotate(90)
                    }
                    DockButton {
                        glyph: window.session.favorite ? "liked" : "star"
                        hint: window.session.favorite ? qsTr("Remove from favorites") : qsTr("Add to favorites")
                        keyLabel: qsTr("H")
                        onClicked: window.session.toggleFavorite()
                    }
                    DockButton {
                        glyph: "info"
                        hint: qsTr("Photo information")
                        keyLabel: qsTr("I")
                        onClicked: window.showArticle(false)
                    }
                }
            }
        }
        Rectangle {
            visible: window.session.error !== ""
            width: Math.min(540, stage.width - 44)
            height: Math.min(stage.height - 20, errors.height + 20)
            anchors.horizontalCenter: parent.horizontalCenter
            y: Math.max(10, stage.height - dock.height - height - 10)
            color: "#fa25252d"
            radius: 12
            border.color: "#33ffffff"
            MouseArea {
                anchors.fill: parent
            }
            Row {
                id: errors
                anchors.centerIn: parent
                spacing: 10
                Caption {
                    anchors.verticalCenter: parent.verticalCenter
                    width: parent.parent.width - 150
                    text: window.session.error
                    wrapMode: Text.Wrap
                    maximumLineCount: 8
                    Accessible.role: Accessible.AlertMessage
                }
                PhotoButton {
                    anchors.verticalCenter: parent.verticalCenter
                    text: qsTr("Retry")
                    enabled: window.hasPhoto && !window.session.busy
                    onClicked: window.session.retry()
                }
                PhotoButton {
                    anchors.verticalCenter: parent.verticalCenter
                    glyph: "close"
                    hint: qsTr("Dismiss")
                    onClicked: window.session.clearError()
                }
            }
        }

        DropArea {
            anchors.fill: parent
            enabled: !window.modalOpen
            onEntered: drag => drag.accepted = drag.hasUrls
            onDropped: drop => {
                if (drop.hasUrls) {
                    window.session.openUrl(drop.urls[0]);
                    drop.acceptProposedAction();
                }
            }
            Rectangle {
                visible: parent.containsDrag
                anchors.fill: parent
                anchors.margins: 14
                radius: 16
                color: "#e6101117"
                border.color: "#bbffffff"
                border.width: 2
                Caption {
                    anchors.centerIn: parent
                    font.pixelSize: 22
                    text: qsTr("Drop a photo to open")
                }
            }
        }
    }

    component DockButton: PhotoButton {
        round: true
        hoverEnabled: true
        glyphSize: 18
        hintOffset: toolbar.y
        topInset: 2
        bottomInset: 2
        leftInset: 2
        rightInset: 2
    }

    component StepButton: DockButton {
        required property int direction
        objectName: direction < 0 ? "previousPhoto" : "nextPhoto"
        glyph: direction > 0 ? "right" : "left"
        hint: direction > 0 ? qsTr("Next photo") : qsTr("Previous photo")
        keyLabel: direction > 0 ? "→" : "←"
        enabled: direction > 0 ? window.session.index + 1 < window.session.count : window.session.index > 0
        onClicked: window.session.step(direction)
    }

    component Panel: Popup {
        modal: true
        dim: false
        focus: true
        width: 254
        y: window.narrow && !window.shortWindow ? 54 : topBar.rowCenter + 26
        padding: 7
        background: Rectangle {
            color: "#fa202127"
            radius: 15
            border.color: "#23ffffff"
        }
        onClosed: stage.forceActiveFocus()
    }
    component MenuAction: PhotoButton {
        width: 240
        alignLeft: true
        glyphSize: 17
        labelLimit: 185
    }

    Panel {
        id: collections
        x: window.edge + (window.compact ? 0 : 125)
        contentItem: Column {
            MenuAction {
                glyph: window.session.favoritesOnly ? "folder" : "star"
                text: window.session.favoritesOnly ? qsTr("Browse photos") : qsTr("Favorites")
                onClicked: {
                    collections.close();
                    window.session.toggleFavorites();
                }
            }
            MenuAction {
                glyph: "open"
                text: qsTr("Open folder…")
                onClicked: {
                    collections.close();
                    window.openFolder();
                }
            }
        }
    }

    Panel {
        id: options
        x: window.width - width - window.edge
        contentItem: Column {
            Caption {
                visible: window.hasPhoto && !window.grid
                width: 240
                padding: 10
                color: "#bcffffff"
                elide: Text.ElideMiddle
                text: window.session.fileName
            }
            MenuAction {
                visible: !window.grid && !window.shortWindow
                glyph: "strip"
                text: window.strip ? qsTr("Hide filmstrip") : qsTr("Show filmstrip")
                onClicked: {
                    window.strip = !window.strip;
                    options.close();
                }
            }
            MenuAction {
                visible: !window.grid && window.session.paired
                text: qsTr("Switch RAW / JPEG")
                onClicked: {
                    options.close();
                    window.session.switchPair();
                }
            }
            MenuAction {
                visible: !window.grid && window.hasPhoto
                enabled: window.session.canSave
                text: enabled ? qsTr("Save rotation") : window.session.rotation ? qsTr("Safe save unavailable") : qsTr("Rotate before saving")
                onClicked: {
                    options.close();
                    window.session.save();
                }
            }
            MenuAction {
                visible: !window.grid && window.hasPhoto
                enabled: !!window.session.imageSource && !window.session.busy
                text: window.trashLabel + "…"
                onClicked: {
                    options.close();
                    window.askForTrash();
                }
            }
            MenuAction {
                glyph: "keys"
                text: qsTr("Keyboard shortcuts")
                onClicked: {
                    options.close();
                    window.showArticle(true);
                }
            }
            MenuAction {
                text: qsTr("Preferences…")
                onClicked: {
                    options.close();
                    window.showPreferences();
                }
            }
            MenuAction {
                glyph: "close"
                text: qsTr("Close viewer")
                onClicked: window.session.closeViewer()
            }
        }
    }

    Panel {
        id: article
        property bool help: false
        width: Math.min(window.width * .92, help ? 408 : 340)
        height: Math.min(window.height * .78, body.implicitHeight + 96)
        x: help ? (window.width - width) / 2 : window.width - window.edge - width
        y: help ? (window.height - height) / 2 : Math.max(48, topBar.height)
        padding: 20
        contentItem: Item {
            Caption {
                text: article.help ? qsTr("Keyboard shortcuts") : qsTr("Photo info")
                font.pixelSize: 17
                font.weight: Font.DemiBold
                y: 7
            }
            PhotoButton {
                anchors.right: parent.right
                glyph: "close"
                hint: qsTr("Close")
                onClicked: article.close()
            }
            ScrollView {
                anchors.fill: parent
                anchors.topMargin: 46
                clip: true
                TextArea {
                    id: body
                    readOnly: true
                    selectByMouse: true
                    color: "#eeeef2"
                    font.pixelSize: 14
                    textFormat: TextEdit.PlainText
                    wrapMode: TextEdit.Wrap
                    text: article.help ? qsTr("←  →     Previous / next photo\n−  +        Zoom out / in\n0  1         Fit / actual size\nR            Rotate right (Shift+R for left)\nH            Toggle favorite\nI             Photo information\nT            Toggle filmstrip\nSpace    Slideshow\nG           Grid / viewer\nF            Toggle fit to screen\nO           Open photo\nDelete   Move to trash…\nEsc        Go back or close\n\nScroll to zoom, drag to pan, or double-click to toggle actual size.") : window.session.details || window.session.fileName
                }
            }
        }
    }

    Panel {
        id: confirm
        property string targetPath
        width: Math.min(460, window.width - 32)
        anchors.centerIn: parent
        padding: 20
        closePolicy: Popup.CloseOnEscape
        onOpened: cancel.forceActiveFocus()
        contentItem: Column {
            spacing: 14
            Caption {
                text: window.trashLabel + "?"
                font.pixelSize: 17
                font.weight: Font.DemiBold
            }
            ScrollView {
                width: parent.width
                height: Math.min(window.height * .33, target.implicitHeight)
                clip: true
                TextArea {
                    id: target
                    color: "white"
                    textFormat: TextEdit.PlainText
                    readOnly: true
                    text: confirm.targetPath
                    wrapMode: TextEdit.Wrap
                }
            }
            Row {
                anchors.right: parent.right
                spacing: 10
                PhotoButton {
                    id: cancel
                    text: qsTr("Cancel")
                    outlined: true
                    onClicked: confirm.close()
                }
                PhotoButton {
                    text: window.trashLabel
                    enabled: window.currentPath === confirm.targetPath && !window.session.busy
                    onClicked: {
                        confirm.close();
                        window.session.trash();
                    }
                }
            }
        }
    }
}
