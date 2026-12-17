pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Dialogs as Dialogs
import VShot

ApplicationWindow {
    id: window

    required property var session
    readonly property string currentPath: session.path
    readonly property bool hasPhoto: currentPath !== ""
    readonly property bool zoomed: view.scale > view.fitScale
    readonly property bool covering: zoomed || session.playing
    readonly property bool compact: width <= 990
    readonly property bool narrow: width <= 740
    readonly property bool shortWindow: height <= 530
    readonly property int edge: narrow ? 14 : Math.max(18, Math.min(46, width * .0235))
    readonly property bool modalOpen: collections.visible || options.visible || article.visible || confirm.visible || files.visible || folders.visible || preferences.visible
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
    color: "transparent"
    title: "VShot"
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
        surface: Qt.size(window.width, window.height)
        source: window.session.imageSize
        rotation: window.session.rotation
        immersive: window.session.playing
        filmstrip: window.strip
        pinned: window.modalOpen || window.grid || !window.hasPhoto || topBar.held || dock.held || previous.held || next.held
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

    Shortcut {
        sequences: [StandardKey.Open]
        enabled: !window.modalOpen
        onActivated: window.openPhoto()
    }

    Shortcut {
        sequences: [StandardKey.Save]
        enabled: !window.modalOpen && !window.grid && window.session.canSave
        onActivated: window.session.save()
    }

    Shortcut {
        sequences: [StandardKey.Preferences]
        enabled: !window.modalOpen
        onActivated: {
            window.pause();
            preferences.show();
        }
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
                window.session.toggleWindow();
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
            onPointChanged: {
                if (!panGesture.active && !pinch.active && !window.modalOpen && !window.grid)
                    view.pointerMoved(point.position);
            }
        }

        Image {
            id: photo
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
            currentIndex: window.session.index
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
                y: window.narrow && !window.shortWindow ? 10 : (parent.height - height) / 2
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
                y: window.narrow ? 62 : (parent.height - height) / 2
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
                    glyph: window.flags & Qt.FramelessWindowHint ? "exit" : "full"
                    hint: qsTr("Toggle window mode (F)")
                    onClicked: window.session.toggleWindow()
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

        Arrow {
            id: previous
            side: Viewport.Left
            x: view.arrowInset
        }
        Arrow {
            id: next
            side: Viewport.Right
            x: parent.width - view.arrowInset - width
        }

        Bar {
            id: dock
            readonly property bool stacked: width <= 900 && reel.visible
            readonly property int inset: Math.max(window.edge, (width - 1540) / 2 + window.edge)
            readonly property int thumbSize: Math.max(42, Math.min(56, width * .0355)) + 6
            readonly property int rowY: stacked ? height - 46 : (height - 36 - (height > 60 ? Math.min(20, window.height * .016) : 0)) / 2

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
                        color: "#aa000000"
                    }
                }
            }

            Row {
                x: dock.inset - 7
                y: dock.rowY
                spacing: 1
                PhotoButton {
                    width: 36
                    glyph: window.session.playing ? "pause" : "play"
                    glyphSize: 16
                    round: true
                    outlined: true
                    enabled: window.session.count > 1
                    hint: window.session.playing ? qsTr("Pause slideshow (Space)") : qsTr("Start slideshow (Space)")
                    onClicked: window.session.togglePlay()
                }
                Divider {}
                PhotoButton {
                    glyph: "minus"
                    hint: qsTr("Zoom out (−)")
                    enabled: view.scale > Math.min(.1, view.fitScale)
                    onClicked: view.zoomBy(.8, view.center)
                }
                PhotoButton {
                    width: 45
                    text: Math.round(view.scale * 100) + "%"
                    hint: qsTr("Actual size (1)")
                    onClicked: view.actualSize()
                }
                PhotoButton {
                    glyph: "plus"
                    hint: qsTr("Zoom in (+)")
                    enabled: view.scale < 5
                    onClicked: view.zoomBy(1.25, view.center)
                }
                PhotoButton {
                    glyph: "fit"
                    hint: qsTr("Fit to window (0)")
                    onClicked: view.fit()
                }
            }

            Row {
                id: reel
                visible: window.strip && !window.shortWindow
                anchors.horizontalCenter: parent.horizontalCenter
                y: dock.stacked ? 9 : dock.rowY + 18 - height / 2
                spacing: 3
                StepButton {
                    anchors.verticalCenter: parent.verticalCenter
                    direction: -1
                }
                ListView {
                    id: film
                    width: Math.min(window.session.count * dock.thumbSize, dock.width - dock.inset * 2 - (dock.stacked ? 78 : 548))
                    height: dock.thumbSize
                    model: !window.grid && window.strip && !window.shortWindow ? window.session.photos : null
                    currentIndex: window.session.index
                    orientation: ListView.Horizontal
                    interactive: false
                    clip: true
                    keyNavigationEnabled: false
                    highlightMoveDuration: 0
                    Accessible.name: qsTr("Filmstrip")
                    onWidthChanged: positionViewAtIndex(currentIndex, ListView.Center)
                    onCurrentIndexChanged: positionViewAtIndex(currentIndex, ListView.Center)
                    delegate: Thumbnail {
                        width: dock.thumbSize
                        height: width
                        small: true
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
                StepButton {
                    anchors.verticalCenter: parent.verticalCenter
                    direction: 1
                }
            }

            Row {
                anchors.right: parent.right
                anchors.rightMargin: dock.inset - 7
                y: dock.rowY
                spacing: 1
                PhotoButton {
                    glyph: "ccw"
                    hint: qsTr("Rotate left (Shift+R)")
                    onClicked: window.session.rotate(-90)
                }
                PhotoButton {
                    glyph: "cw"
                    hint: qsTr("Rotate right (R)")
                    onClicked: window.session.rotate(90)
                }
                Divider {}
                PhotoButton {
                    glyph: window.session.favorite ? "liked" : "star"
                    hint: window.session.favorite ? qsTr("Remove from favorites (H)") : qsTr("Add to favorites (H)")
                    onClicked: window.session.toggleFavorite()
                }
                PhotoButton {
                    glyph: "info"
                    hint: qsTr("Photo information (I)")
                    onClicked: window.showArticle(false)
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

    component StepButton: PhotoButton {
        required property int direction
        glyph: direction > 0 ? "right" : "left"
        hint: direction > 0 ? qsTr("Next photo (→)") : qsTr("Previous photo (←)")
        enabled: direction > 0 ? window.session.index + 1 < window.session.count : window.session.index > 0
        onClicked: window.session.step(direction)
    }

    component Arrow: Bar {
        width: window.narrow ? 38 : 48
        height: width
        y: (stage.height - height) / 2
        shown: !window.grid && window.hasPhoto && (view.controls === Viewport.All || view.controls === side)

        StepButton {
            anchors.fill: parent
            outlined: true
            round: true
            direction: parent.side === Viewport.Left ? -1 : 1
            glyphSize: 24
        }
    }

    component Panel: Popup {
        modal: true
        dim: false
        focus: true
        width: 254
        y: window.narrow && !window.shortWindow ? 54 : topBar.height / 2 + 26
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
                    window.pause();
                    folders.open();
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
                    window.pause();
                    preferences.show();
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
        y: help ? (window.height - height) / 2 : topBar.height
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
                    text: article.help ? qsTr("←  →     Previous / next photo\n−  +        Zoom out / in\n0  1         Fit / actual size\nR            Rotate right (Shift+R for left)\nH            Toggle favorite\nI             Photo information\nT            Toggle filmstrip\nSpace    Slideshow\nG           Grid / viewer\nF            Toggle window mode\nO           Open photo\nDelete   Move to trash…\nEsc        Go back or close\n\nScroll to zoom, drag to pan, or double-click to toggle actual size.") : window.session.details || window.session.fileName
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
