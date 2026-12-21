pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Dialogs as Dialogs
import ShotView

ApplicationWindow {
    id: window

    required property var session
    property var defaultViewer: null
    readonly property bool nativeMenus: Qt.platform.os === "osx"
    readonly property string currentPath: session.path
    readonly property bool hasPhoto: currentPath !== ""
    readonly property bool zoomed: view.scale > view.fitScale
    property bool fitToScreen: false
    readonly property bool covering: zoomed || view.immersive || view.repositioned
    readonly property bool compact: width <= 990
    readonly property bool narrow: width <= 740
    readonly property bool shortWindow: height <= 530
    readonly property int edge: narrow ? 14 : Math.max(18, Math.min(46, width * .0235))
    readonly property bool modalOpen: collections.visible || options.visible || article.visible || confirm.visible || files.visible || folders.visible || settings.visible || about.visible
    readonly property string trashLabel: Qt.platform.os === "windows" ? qsTr("Move to Recycle Bin") : qsTr("Move to Trash")
    property bool grid: false
    property MacMenuBar nativeMenu
    property bool strip: session.filmstripOnOpen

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

    function showSettings() {
        pause();
        settings.open();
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
        if (!session.confirmTrash) {
            session.trash();
            return;
        }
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
    title: "ShotView"
    Component {
        id: macMenu
        MacMenuBar {
            viewer: window
            viewport: view
        }
    }
    Component.onCompleted: {
        if (nativeMenus) {
            nativeMenu = macMenu.createObject(window);
            menuBar = nativeMenu;
        }
    }
    onCurrentPathChanged: {
        if (!session.playing || view.repositioned)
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
            window.strip = window.session.filmstripOnOpen;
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
        idleDelay: window.session.hideControlsAfter * 1000
        nativeMenuInset: window.nativeMenus ? Math.max(12, stage.SafeArea.margins.top) : -1
        pinned: window.modalOpen || window.grid || !window.hasPhoto || topBar.held || closeBar.held || dock.held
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

    Settings {
        id: settings
        session: window.session
        defaultViewer: window.defaultViewer
    }

    Dialogs.MessageDialog {
        id: about
        title: qsTr("About ShotView")
        text: "ShotView"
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
        onActivated: window.showSettings()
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
        readonly property bool requested: !pinch.active && (view.controls === Viewport.All || view.controls === side)
        property real shadeOpacity: window.covering && shown ? 1 : 0
        animate: !window.session.reducedMotion
        fastFade: window.zoomed || pinch.active
        Behavior on shadeOpacity {
            enabled: !window.session.reducedMotion
            NumberAnimation {
                duration: 120
            }
        }
    }

    Rectangle {
        id: stage
        objectName: "photoStage"

        function overImage(x: real, y: real): bool {
            return photo.visible && photo.contains(photo.mapFromItem(stage, x, y));
        }

        anchors.fill: parent
        focus: true
        color: Qt.rgba(0.051, 0.055, 0.075, window.session.dim / 100)

        Keys.onPressed: event => {
            if (window.modalOpen || (event.modifiers & (Qt.ControlModifier | Qt.MetaModifier | Qt.AltModifier)))
                return;
            if (window.nativeMenus && window.nativeMenu?.owns(event.key, event.modifiers))
                return;
            if (!window.zoomed || event.key === Qt.Key_Tab || event.key === Qt.Key_Backtab)
                view.wake();
            switch (event.key) {
            case Qt.Key_Escape:
                if (event.isAutoRepeat)
                    break;
                if (window.session.error)
                    window.session.clearError();
                else if (defaultOffer.visible)
                    window.defaultViewer.answerOffer(false);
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
            case Qt.Key_Right:
                {
                    const direction = event.key === Qt.Key_Right ? 1 : -1;
                    if (window.zoomed)
                        view.panBy(Qt.point(-40 * direction, 0));
                    else
                        window.session.step(direction);
                    break;
                }
            case Qt.Key_Up:
            case Qt.Key_Down:
                if (!window.zoomed)
                    return;
                view.panBy(Qt.point(0, event.key === Qt.Key_Down ? -40 : 40));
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
                if (!panGesture.active && !pinch.active && !zoomWheel.zooming && !window.modalOpen && !window.grid)
                    view.pointerMoved(cursorPosition);
            }
        }

        Image {
            id: photo
            property real centerX: view.center.x
            property real centerY: view.center.y
            ZoomMotion on centerX {}
            ZoomMotion on centerY {}
            ZoomMotion on width {}
            objectName: "mainPhoto"
            visible: !window.grid && window.hasPhoto && (status === Image.Ready || status === Image.Loading)
            retainWhileLoading: true
            cache: false
            source: window.session.imageSource
            width: Math.max(0, view.source.width * view.scale)
            height: view.source.width > 0 ? width * view.source.height / view.source.width : 0
            x: centerX - width / 2
            y: centerY - height / 2
            rotation: view.rotation
            onStatusChanged: {
                if (status === Image.Ready && source.toString())
                    window.defaultViewer?.offer();
            }
            Accessible.role: Accessible.Graphic
            Accessible.name: window.session.fileName
            HoverHandler {
                cursorShape: Qt.OpenHandCursor
            }
        }

        Item {
            id: gestures
            anchors.fill: parent
            visible: !window.grid
            WheelHandler {
                id: zoomWheel
                property bool zooming: false
                property bool pixelScroll: false
                property bool browsing: false
                property real browseDelta: 0
                target: null
                acceptedDevices: PointerDevice.Mouse | PointerDevice.TouchPad
                onActiveChanged: {
                    if (!active) {
                        zooming = false;
                        browsing = false;
                        browseDelta = 0;
                    }
                }
                onWheel: event => {
                    const delta = event.pixelDelta.y || event.angleDelta.y;
                    // Keep the gesture on the photo even when the pointer crosses the filmstrip.
                    if (window.modalOpen || !delta || (!zooming && !browsing && !stage.overImage(event.x, event.y)))
                        return;
                    if (window.session.scrollChangesPhoto && !window.zoomed) {
                        zooming = false;
                        browsing = true;
                        browseDelta += event.pixelDelta.y ? event.pixelDelta.y * 2 : event.angleDelta.y;
                        while (Math.abs(browseDelta) >= 120) {
                            const direction = Math.sign(browseDelta);
                            browseDelta -= direction * 120;
                            window.session.step(-direction);
                        }
                        return;
                    }
                    browsing = false;
                    browseDelta = 0;
                    pixelScroll = event.pixelDelta.y !== 0;
                    zooming = true;
                    view.zoomBy(Math.exp(.0015 * Math.max(-100, Math.min(100, delta))), Qt.point(event.x, event.y));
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
                property bool swipe: false
                property bool movingPhoto: false
                onTranslationChanged: delta => {
                    if (movingPhoto && !pinch.active)
                        view.panBy(delta);
                }
                onActiveChanged: {
                    if (active) {
                        swipe = !window.zoomed && centroid.device.type === PointerDevice.TouchScreen;
                        movingPhoto = !swipe && stage.overImage(centroid.pressPosition.x, centroid.pressPosition.y);
                        return;
                    }
                    movingPhoto = false;
                    const dx = centroid.position.x - centroid.pressPosition.x;
                    const dy = centroid.position.y - centroid.pressPosition.y;
                    if (swipe && !pinch.active && Math.abs(dx) > Math.max(45, Math.abs(dy)))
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

        PhotoLoading {
            objectName: "photoLoading"
            anchors.centerIn: parent
            waiting: window.session.busy && !photo.visible && !window.grid
            animate: !window.session.reducedMotion
        }

        EmptyViewer {
            visible: !window.session.busy && !window.hasPhoto && !window.session.favoritesOnly
            anchors.centerIn: parent
            scale: Math.min(1, (stage.height - 2 * view.headerHeight) / height)
            compact: window.shortWindow
            animate: !window.session.reducedMotion
            onOpenRequested: window.openPhoto()
        }

        Column {
            visible: !window.session.busy && (window.hasPhoto ? !window.grid && !window.session.imageSource && !window.session.error : window.session.favoritesOnly)
            anchors.centerIn: parent
            spacing: 18
            Caption {
                anchors.horizontalCenter: parent.horizontalCenter
                font.pixelSize: 23
                text: window.hasPhoto ? qsTr("Couldn’t open photo") : qsTr("No favorites yet")
            }
            PhotoButton {
                objectName: "retryPhoto"
                anchors.horizontalCenter: parent.horizontalCenter
                visible: window.hasPhoto
                outlined: true
                text: qsTr("Retry")
                onClicked: window.session.retry()
            }
            PhotoButton {
                anchors.horizontalCenter: parent.horizontalCenter
                outlined: true
                glyph: "open"
                objectName: "openPhotos"
                readonly property bool emptyFavorites: !window.hasPhoto && window.session.favoritesOnly
                text: emptyFavorites ? qsTr("Browse photos") : qsTr("Open photos")
                onClicked: emptyFavorites ? window.session.toggleFavorites() : window.openPhoto()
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
            shown: !window.nativeMenus && requested
            readonly property real rowCenter: (height + stage.SafeArea.margins.top) / 2
            width: parent.width
            height: view.headerHeight
            side: Viewport.Top

            Rectangle {
                opacity: topBar.shadeOpacity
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
                    source: "qrc:/qt/qml/ShotView/icons/mark.svg"
                }
                Caption {
                    anchors.verticalCenter: parent.verticalCenter
                    visible: !window.compact
                    text: "ShotView"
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
                visible: window.grid && !window.shortWindow && window.hasPhoto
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
                FavoriteButton {}
                PhotoButton {
                    glyph: "close"
                    hint: qsTr("Close (Esc)")
                    onClicked: window.session.closeViewer()
                }
            }
        }

        // macOS has no viewer header, so favorite and close sit below where the menu bar appears.
        Bar {
            id: closeBar
            shown: window.nativeMenus && requested
            x: parent.width - width - window.edge + 9
            y: Math.max(view.nativeMenuInset, 28) + 6
            width: closeRow.width
            height: closeRow.height
            side: Viewport.Top

            Rectangle {
                anchors.fill: parent
                radius: 4
                color: "#70000000"
                opacity: closeBar.shadeOpacity
            }
            Row {
                id: closeRow
                FavoriteButton {
                    objectName: "favoriteButton"
                }
                PhotoButton {
                    id: closeButton
                    objectName: "closeButton"
                    glyph: "close"
                    hint: qsTr("Close (Esc)")
                    onClicked: window.session.closeViewer()
                }
            }
        }

        // The photo's name is embossed into its bottom-left corner, reading upward.
        Bar {
            id: nameBar
            readonly property bool turned: view.rotation % 180 !== 0
            readonly property real shownWidth: turned ? photo.height : photo.width
            readonly property real shownHeight: turned ? photo.width : photo.height
            objectName: "photoNameBar"
            shown: !window.grid && window.hasPhoto && photo.visible && requested
            x: photo.centerX - shownWidth / 2 + 14
            y: photo.centerY + shownHeight / 2 - height - 14
            width: photoName.width
            height: photoName.height
            side: Viewport.Bottom

            PhotoName {
                id: photoName
                objectName: "photoName"
                compact: window.compact
                length: Math.max(0, nameBar.shownHeight - 28)
                fileName: window.session.fileName
            }
        }

        Bar {
            id: dock
            readonly property color accent: "#ffb65c"
            readonly property bool tight: width < 560
            readonly property bool stacked: film.visible && window.narrow
            readonly property real inset: Math.max(window.edge, (width - (stacked ? 490 : 1180)) / 2)
            readonly property real rowCenter: stacked ? height - 30 : height / 2

            width: parent.width
            height: view.dockHeight
            anchors.bottom: parent.bottom
            side: Viewport.Bottom
            shown: !window.grid && window.hasPhoto && requested
            Accessible.role: Accessible.Grouping
            Accessible.name: qsTr("Photo controls")

            Rectangle {
                opacity: dock.shadeOpacity
                width: parent.width
                height: parent.height + 94
                anchors.bottom: parent.bottom
                gradient: Gradient {
                    GradientStop {
                        position: 0
                        color: "transparent"
                    }
                    GradientStop {
                        position: .65
                        color: "#ad07090c"
                    }
                    GradientStop {
                        position: 1
                        color: "#de07090c"
                    }
                }
            }

            PhotoDetails {
                objectName: "photoDetails"
                x: dock.inset
                y: dock.rowCenter - height / 2
                width: Math.max(0, (film.visible && !dock.stacked ? film.x : toolbar.x) - x - 14)
                compact: window.compact
                accent: dock.accent
                current: window.session.index + 1
                count: window.session.count
            }

            ListView {
                id: film
                objectName: "filmstrip"
                readonly property int stride: window.compact ? 48 : 56
                readonly property int sideSpace: dock.stacked ? 0 : Math.max(toolbar.width, 212) + 14
                readonly property real availableWidth: dock.width - 2 * (dock.inset + sideSpace)
                readonly property int neighbors: Math.max(0, Math.min(4, Math.floor((availableWidth / stride - 1) / 2)))
                visible: window.strip && !window.shortWindow
                anchors.horizontalCenter: parent.horizontalCenter
                y: (dock.stacked ? 40 : dock.rowCenter) - height / 2
                width: stride * (2 * neighbors + 1)
                height: 42
                // Keep the selection centered across grid and filmstrip visibility changes.
                model: window.session.photos
                currentIndex: window.session.index
                orientation: ListView.Horizontal
                cacheBuffer: 0
                interactive: false
                keyNavigationEnabled: false
                preferredHighlightBegin: (width - stride) / 2
                preferredHighlightEnd: preferredHighlightBegin + stride
                highlightRangeMode: ListView.StrictlyEnforceRange
                highlightMoveDuration: window.session.reducedMotion ? 0 : 180
                highlightMoveVelocity: -1
                Accessible.name: qsTr("Filmstrip")
                delegate: Thumbnail {
                    // Animate only the picture and border, keeping pointer targets fixed.
                    readonly property real distance: Math.abs(x - film.contentX - film.preferredHighlightBegin) / film.stride
                    property real lift: hovered && dock.shown ? 1 : 0
                    Behavior on lift {
                        enabled: !window.session.reducedMotion
                        NumberAnimation {
                            duration: 240
                            easing.type: Easing.OutCubic
                        }
                    }
                    visible: distance < film.neighbors + .5
                    width: film.stride
                    height: film.height
                    z: lift > 0 ? 2 : selected ? 1 : 0
                    leftInset: (selected ? -2 : 4) - 9 * lift
                    rightInset: leftInset
                    topInset: (selected ? 0 : 5) - 18 * lift
                    bottomInset: (selected ? 0 : 5) + 6 * lift
                    small: true
                    accent: dock.accent
                    hoverEnabled: true
                    opacity: selected ? 1 : .76 + .24 * lift
                    selected: index === window.session.index
                    onClicked: window.session.select(index)
                }
                MouseArea {
                    property real travel: 0
                    anchors.fill: parent
                    enabled: !zoomWheel.zooming && !zoomWheel.browsing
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

            Row {
                id: toolbar
                x: dock.width - dock.inset - width
                y: dock.rowCenter - height / 2
                spacing: dock.tight ? 1 : 7
                Row {
                    spacing: dock.tight ? 0 : 4
                    StepButton {
                        direction: -1
                    }
                    Button {
                        id: play
                        objectName: "slideshowButton"
                        width: 38
                        height: 38
                        focusPolicy: Qt.TabFocus
                        enabled: window.session.count > 1
                        icon.source: window.session.playing ? "icons/pause.svg" : "icons/play.svg"
                        icon.color: "#ffc985"
                        icon.width: 16
                        icon.height: 16
                        opacity: enabled ? 1 : .34
                        Accessible.name: window.session.playing ? qsTr("Pause slideshow (Space)") : qsTr("Start slideshow (Space)")
                        ToolTip.text: Accessible.name
                        ToolTip.delay: 600
                        ToolTip.visible: visible && enabled && hovered && !down
                        background: Rectangle {
                            radius: 2
                            // A light gold tint, like the outlined Preferences action, not a solid block.
                            color: play.down ? "#40ffc985" : play.hovered ? "#2effc985" : "#1affc985"
                            border.width: play.visualFocus ? 2 : 1
                            border.color: play.visualFocus ? "#ffc985" : "#8cffc985"
                        }
                        HoverHandler {
                            cursorShape: Qt.PointingHandCursor
                        }
                        onClicked: window.session.togglePlay()
                    }
                    StepButton {
                        direction: 1
                    }
                }
                Divider {
                    visible: !window.compact
                    anchors.verticalCenter: parent.verticalCenter
                    width: 10
                }
                FlatDockButton {
                    id: zoom
                    objectName: "zoomButton"
                    readonly property bool fitted: !view.repositioned && Math.abs(view.scale - view.fitScale) < .00001
                    width: 50
                    hint: fitted ? qsTr("Actual size") : qsTr("Fit to window")
                    keyLabel: fitted ? qsTr("1") : qsTr("0")
                    text: Math.round(view.scale * 100) + "%"
                    Accessible.name: text + ", " + hint + " (" + keyLabel + ")"
                    onClicked: fitted ? view.actualSize() : view.fit()
                    contentItem: Column {
                        spacing: 3
                        topPadding: 5
                        Item {
                            anchors.horizontalCenter: parent.horizontalCenter
                            width: 45
                            height: 7
                            Repeater {
                                model: 9
                                Rectangle {
                                    required property int index
                                    x: Math.round(index * 5.5)
                                    y: 3
                                    width: 1
                                    height: 4
                                    color: zoom.hovered ? "white" : "#bbffffff"
                                }
                            }
                            Rectangle {
                                // Center fit on the scale and show each doubling to the right.
                                x: Math.round(21 + Math.max(-21, Math.min(21, 16.5 * Math.log2(view.scale / view.fitScale))))
                                width: 2
                                height: 7
                                color: dock.accent
                            }
                        }
                        Caption {
                            anchors.horizontalCenter: parent.horizontalCenter
                            text: zoom.text
                            color: zoom.down ? "#ffcf8e" : zoom.hovered ? dock.accent : "#fafafa"
                            style: Text.Outline
                            styleColor: "#60000000"
                            font.family: window.nativeMenus ? "Menlo" : "Consolas"
                            font.pixelSize: 12
                        }
                    }
                }
            }
        }
        Toast {
            id: toast
            objectName: "toast"
            message: window.session.error
            action: window.session.errorAction
            animate: !window.session.reducedMotion
            anchors.horizontalCenter: parent.horizontalCenter
            y: Math.max(10, stage.height - view.dockHeight - 24 - height)
            onActed: window.session.resolveError()
            onDismissed: window.session.clearError()

            Connections {
                target: window.session
                function onFailed() {
                    toast.restart();
                }
            }
        }

        DefaultOffer {
            id: defaultOffer
            visible: !!window.defaultViewer?.offering && photo.visible && !window.session.playing
            anchors.right: parent.right
            anchors.bottom: parent.bottom
            // Sit inside a wide photo, but beside a narrow one.
            anchors.rightMargin: Math.max(window.edge, photo.width > 2 * width ? (stage.width - photo.width) / 2 + 24 : 0)
            anchors.bottomMargin: view.dockHeight + 24
            transformOrigin: Item.BottomRight
            scale: Math.min(1, (stage.width - 2 * window.edge) / width)
            compact: window.shortWindow || window.height < 620
            thumbnail: window.session.thumbnail
            onAnswered: accepted => {
                window.defaultViewer.answerOffer(accepted);
                stage.forceActiveFocus();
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
                radius: 4
                color: "#e6101012"
                border.color: "#ffc985"
                border.width: 2
                Caption {
                    anchors.centerIn: parent
                    font.pixelSize: 22
                    text: qsTr("Drop a photo to open")
                }
            }
        }
    }

    component ZoomMotion: Behavior {
        // Trackpad gestures already deliver continuous motion. Only ease discrete steps.
        readonly property bool direct: pinch.active || panGesture.active || (zoomWheel.zooming && zoomWheel.pixelScroll)
        enabled: !direct && !window.session.reducedMotion && photo.width > 0 && view.source.width > 0
        SpringAnimation {
            spring: 13
            damping: .71
            epsilon: .05
        }
    }

    component FavoriteButton: PhotoButton {
        visible: window.hasPhoto && !window.grid
        glyph: window.session.favorite ? "liked" : "star"
        hint: window.session.favorite ? qsTr("Remove from favorites") : qsTr("Add to favorites")
        keyLabel: qsTr("H")
        onClicked: window.session.toggleFavorite()
    }

    component DockButton: PhotoButton {
        round: true
        hoverEnabled: true
        glyphSize: 18
        width: dock.tight ? 30 : 36
        height: 38
        hintOffset: dock.stacked ? toolbar.y : 10
        topInset: 2
        bottomInset: 2
        leftInset: 2
        rightInset: 2
    }

    component FlatDockButton: DockButton {
        id: button
        background: Rectangle {
            color: "transparent"
            radius: 2
            border.width: button.visualFocus ? 2 : 0
            border.color: "#ffc985"
        }
    }

    component StepButton: FlatDockButton {
        required property int direction
        objectName: direction < 0 ? "previousPhoto" : "nextPhoto"
        glyph: direction > 0 ? "right" : "left"
        glyphSize: down ? 16 : hovered ? 20 : 18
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
            color: "#101012"
            radius: 4
            border.color: "#17ffffff"
        }
        onClosed: stage.forceActiveFocus()
    }
    component MenuAction: PhotoButton {
        width: 240
        height: window.shortWindow ? 32 : 36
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
        margins: 6
        contentItem: Column {
            Caption {
                visible: window.hasPhoto && !window.grid && !window.shortWindow
                width: 240
                padding: 10
                color: "#bcffffff"
                elide: Text.ElideMiddle
                text: window.session.fileName
            }
            MenuAction {
                visible: !window.grid && window.hasPhoto
                glyph: "ccw"
                text: qsTr("Rotate left")
                onClicked: {
                    window.session.rotate(-90);
                    options.close();
                }
            }
            MenuAction {
                visible: !window.grid && window.hasPhoto
                glyph: "cw"
                text: qsTr("Rotate right")
                onClicked: {
                    window.session.rotate(90);
                    options.close();
                }
            }
            MenuAction {
                visible: !window.grid && window.hasPhoto
                glyph: "info"
                text: qsTr("Photo information")
                onClicked: {
                    options.close();
                    window.showArticle(false);
                }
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
                    window.showSettings();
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
                    text: article.help ? qsTr("←  →     Previous / next photo\n−  +        Zoom out / in\n0  1         Fit / actual size\nR            Rotate right (Shift+R for left)\nH            Toggle favorite\nI             Photo information\nT            Toggle filmstrip\nSpace    Slideshow\nG           Grid / viewer\nF            Toggle fit to screen\nO           Open photo\nDelete   Move to trash…\nEsc        Go back or close\n\nDrag the photo to move it, even at fit. Press 0 to recenter. Scroll to zoom or double-click to toggle actual size.") : window.session.details || window.session.fileName
                }
            }
        }
    }

    component DialogButton: Button {
        id: button
        property bool accent: false
        implicitWidth: Math.max(96, implicitContentWidth + 36)
        implicitHeight: 34
        padding: 0
        font.pixelSize: 14
        font.weight: accent ? Font.DemiBold : Font.Medium
        font.letterSpacing: -.15
        opacity: enabled ? 1 : .4
        background: Rectangle {
            radius: 2
            color: button.accent ? (button.down ? "#e6b578" : button.hovered ? "#ffd59e" : "#ffc985") : button.down ? "#33ffffff" : button.hovered ? "#26ffffff" : "#1affffff"
            border.color: button.visualFocus ? (button.accent ? "white" : "#ffc985") : "transparent"
        }
        contentItem: Text {
            text: button.text
            font: button.font
            color: button.accent ? "#1c140a" : "#f2f2f2"
            horizontalAlignment: Text.AlignHCenter
            verticalAlignment: Text.AlignVCenter
        }
    }

    Panel {
        id: confirm
        property string targetPath
        readonly property var parts: targetPath.split(/[\\/]/)
        readonly property bool recycle: Qt.platform.os === "windows"
        width: Math.min(440, window.width - 32)
        anchors.centerIn: parent
        padding: 24
        closePolicy: Popup.CloseOnEscape
        onOpened: cancel.forceActiveFocus()
        // Matches Preferences: slightly see-through, while menus and tooltips stay solid.
        background: Rectangle {
            color: "#e6101012"
            radius: 4
            border.color: "#17ffffff"
        }
        contentItem: Column {
            spacing: 0
            // Return answers with the highlighted action, as in a macOS dialog; Esc cancels.
            Keys.onReturnPressed: confirmTrash.clicked()
            Keys.onEnterPressed: confirmTrash.clicked()
            Text {
                width: parent.width
                text: (confirm.recycle ? qsTr("Move “%1” to the Recycle Bin?") : qsTr("Move “%1” to the Trash?")).arg(confirm.parts[confirm.parts.length - 1])
                color: "white"
                font.pixelSize: 20
                font.weight: Font.DemiBold
                font.letterSpacing: -.4
                lineHeight: 1.15
                wrapMode: Text.WrapAtWordBoundaryOrAnywhere
                maximumLineCount: 3
                elide: Text.ElideMiddle
                textFormat: Text.PlainText
            }
            Text {
                width: parent.width
                topPadding: 8
                // The folder's name says where it came from without exposing the whole path.
                text: (confirm.recycle ? qsTr("From “%1”. You can restore it from the Recycle Bin.") : qsTr("From “%1”. You can put it back from the Trash.")).arg(confirm.parts[confirm.parts.length - 2] ?? "")
                color: "#8cffffff"
                font.pixelSize: 13
                font.letterSpacing: -.08
                lineHeight: 1.3
                wrapMode: Text.Wrap
                textFormat: Text.PlainText
            }
            Row {
                anchors.right: parent.right
                topPadding: 22
                spacing: 8
                DialogButton {
                    id: cancel
                    text: qsTr("Cancel")
                    onClicked: confirm.close()
                }
                DialogButton {
                    id: confirmTrash
                    objectName: "confirmTrash"
                    accent: true
                    text: window.trashLabel
                    enabled: window.currentPath === confirm.targetPath && !window.session.busy
                    onClicked: {
                        if (!enabled)
                            return;
                        confirm.close();
                        window.session.trash();
                    }
                }
            }
        }
    }
}
