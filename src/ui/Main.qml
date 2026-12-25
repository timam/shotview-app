pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Dialogs as Dialogs
import ShotView

ApplicationWindow {
    id: window

    required property var session
    property var defaultViewer: null
    readonly property string offerStep: photo.visible && !session.playing ? defaultViewer?.offer ?? "" : ""
    readonly property bool nativeMenus: Qt.platform.os === "osx"
    // Play, share, star, × and the step arrows are drawn to one 20-unit box, so one size matches all.
    readonly property int cornerGlyph: 18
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
    readonly property bool stripOnOpen: session.filmstripOnOpen
    property bool strip: stripOnOpen
    onStripOnOpenChanged: strip = stripOnOpen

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
        if (offerDelay.running)
            offerDelay.restart();
        // The question names the format of the photo that was open.
        if (defaultViewer?.offer === "ask")
            defaultViewer.closeOffer();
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
        function onFolderRevealed() {
            if (film.visible) {
                reveal.restart();
                film.forceLayout(); // Puts the open photo in its place before the first frame.
            }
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
        pinned: window.modalOpen || window.grid || !window.hasPhoto || topBar.held || playBar.held || closeBar.held || dock.held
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
        animate: !window.session.reducedMotion
        picture: emptyViewer.visible ? emptyViewer.photo : window.session.imageSource
        turn: emptyViewer.visible ? 0 : view.rotation
        top: window.nativeMenus ? Math.max(view.nativeMenuInset, 28) : 0
        row: emptyViewer.visible ? emptyViewer.row : dock.y + filmFrame.y + film.height / 2
        photos: emptyViewer.visible ? emptyViewer.photos : [-5, -3, 0, 3, 5].map(away => {
            const count = window.session.count;
            return count ? window.session.thumbnailAt((window.session.index + away + 5 * count) % count) : "";
        })
        whole: {
            if (emptyViewer.visible)
                return emptyViewer.area;
            const turned = view.rotation % 180 !== 0;
            const width = turned ? photo.height : photo.width;
            const height = turned ? photo.width : photo.height;
            return Qt.rect(photo.centerX - width / 2, photo.centerY - height / 2, width, height);
        }
        area: {
            if (emptyViewer.visible)
                return emptyViewer.area;
            if (!photo.visible)
                return Qt.rect(stage.width / 2, stage.height / 2, 0, 0);
            const turned = view.rotation % 180 !== 0;
            const width = Math.min(stage.width, turned ? photo.height : photo.width);
            const height = Math.min(stage.height, turned ? photo.width : photo.height);
            return Qt.rect(photo.centerX - width / 2, photo.centerY - height / 2, width, height);
        }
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
        // A slideshow plays on solid black, whatever the Dim setting.
        color: window.session.playing ? "black" : Qt.rgba(0.051, 0.055, 0.075, window.session.dim / 100)
        Behavior on color {
            enabled: !window.session.reducedMotion
            ColorAnimation {
                duration: 250
            }
        }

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
                else if (window.offerStep === "ask" || window.offerStep === "done")
                    window.defaultViewer.closeOffer();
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
            id: emptyViewer
            visible: !window.session.busy && !window.hasPhoto && !window.session.favoritesOnly
            anchors.fill: parent
            defaultViewer: window.defaultViewer
            header: view.headerHeight
            wordless: settings.visible
            dropping: drop.containsDrag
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
                PlayButton {
                    anchors.verticalCenter: parent.verticalCenter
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
                    glyph: "close-outline"
                    glyphSize: window.cornerGlyph
                    hint: qsTr("Close (Esc)")
                    onClicked: window.session.closeViewer()
                }
            }
        }

        // macOS has no viewer header, so play and share sit top-left, mirroring favorite and close.
        Bar {
            id: playBar
            shown: window.nativeMenus && requested && window.hasPhoto && !window.grid && !settings.visible
            x: window.edge - 9
            y: closeBar.y
            width: leftRow.width
            height: leftRow.height
            side: Viewport.Top

            Row {
                id: leftRow
                spacing: 2
                PlayButton {
                    objectName: "slideshowButton"
                }
                ShareButton {
                    objectName: "shareButton"
                }
            }
        }

        // macOS has no viewer header, so favorite and close sit below where the menu bar appears.
        Bar {
            id: closeBar
            // Preferences has its own ×.
            shown: window.nativeMenus && requested && !settings.visible
            x: parent.width - width - window.edge + 9
            y: Math.max(view.nativeMenuInset, 28) + 6
            width: closeRow.width
            height: closeRow.height
            side: Viewport.Top

            Row {
                id: closeRow
                spacing: 2
                FavoriteButton {
                    objectName: "favoriteButton"
                }
                PhotoButton {
                    id: closeButton
                    objectName: "closeButton"
                    glyph: "close-outline"
                    glyphSize: window.cornerGlyph
                    hint: qsTr("Close (Esc)")
                    onClicked: window.session.closeViewer()
                }
            }
        }

        Bar {
            id: dock
            readonly property bool tight: width < 560
            readonly property bool stacked: film.visible && window.narrow
            readonly property real rowCenter: stacked ? height - 30 : height / 2

            width: parent.width
            height: view.dockHeight
            anchors.bottom: parent.bottom
            side: Viewport.Bottom
            // Stays while it asks about the default viewer, even when the pointer rests.
            // Preferences puts its own frames in the filmstrip's place.
            shown: !window.grid && window.hasPhoto && !settings.visible && (requested || (window.offerStep && !window.zoomed))
            // Places the filmstrip moves aside for that question.
            property real parted: window.offerStep === "ask" ? 2 : window.offerStep ? 1 : 0
            Behavior on parted {
                enabled: !window.session.reducedMotion
                NumberAnimation {
                    duration: 500
                    easing.type: Easing.OutQuint
                }
            }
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

            // Uncovers the filmstrip while the button's frame widens over it.
            Item {
                id: filmFrame
                // Milliseconds since macOS let ShotView see the folder.
                property real time: length
                readonly property int length: window.session.reducedMotion ? 160 : 560
                readonly property bool opening: reveal.running && !window.session.reducedMotion
                // From 0 to 1 while the frame grows from the button to the whole filmstrip.
                property real spread: 1
                // The button's two edges, on their way to the outermost photos. Near the start or end of a
                // long folder there are fewer on one side, and the frame doesn't open over the empty places.
                readonly property real leftEdge: edge(-1, film.currentIndex)
                readonly property real rightEdge: edge(1, film.count - 1 - film.currentIndex)
                function edge(side: int, photos: int): real {
                    const empty = film.scrolls ? Math.max(0, film.neighbors - photos) * film.stride : 0;
                    const button = 1.5 * film.stride - 4;
                    return dock.width / 2 + side * (button + (film.width / 2 - 4 - empty - button) * spread);
                }
                function part(from: real, duration: real): real {
                    return Math.max(0, Math.min(1, (time - from) / duration));
                }
                SequentialAnimation {
                    id: reveal
                    onStarted: arrivals.restart()
                    PropertyAction {
                        target: filmFrame
                        property: "spread"
                        value: window.session.reducedMotion ? 1 : 0
                    }
                    ParallelAnimation {
                        NumberAnimation {
                            target: filmFrame
                            property: "time"
                            from: 0
                            to: filmFrame.length
                            duration: filmFrame.length
                        }
                        SequentialAnimation {
                            PauseAnimation {
                                duration: window.session.reducedMotion ? 0 : 60
                            }
                            NumberAnimation {
                                target: filmFrame
                                property: "spread"
                                to: 1
                                duration: window.session.reducedMotion ? 0 : 500
                                easing.type: Easing.BezierSpline
                                easing.bezierCurve: [.35, 0, .25, 1, 1, 1]
                            }
                        }
                    }
                }
                // Photos that load a little later fade in where they stand.
                Timer {
                    id: arrivals
                    interval: 2000
                }
                clip: opening
                opacity: opening ? part(0, 80) : part(0, 160)
                // The open photo is wider than its place, so the edge moves past it as the frame fades.
                width: opening ? rightEdge - leftEdge + 12 * part(400, 160) : film.width
                height: film.height
                x: opening ? leftEdge - 6 * part(400, 160) : Math.round((dock.width - width) / 2)
                y: (dock.stacked ? 40 : dock.rowCenter) - height / 2

                ListView {
                    id: film
                    objectName: "filmstrip"
                    readonly property int stride: window.compact ? 48 : 56
                    // Room for previous or next beside the strip.
                    readonly property int sideSpace: dock.stacked ? 0 : 52
                    // The strip grows with the window: up to two-thirds of it beside the arrows, or the full width above them.
                    readonly property real availableWidth: (dock.stacked ? dock.width - 2 * window.edge : dock.width * 2 / 3) - 2 * sideSpace
                    readonly property int neighbors: Math.max(0, Math.floor((availableWidth / stride - 1) / 2))
                    // A folder that fits shows every photo in a strip just its size; a longer one scrolls.
                    readonly property bool scrolls: count > 2 * neighbors + 1
                    // A strip that fits the folder grows as it parts. A longer one loses its outer photos instead.
                    readonly property real growth: scrolls ? 0 : Math.min(dock.parted, Math.max(0, Math.floor((dock.width - 2 * window.edge - 2 * sideSpace - width) / 2 / stride)))
                    // The photo that lights the places still loading. It holds during a swipe, so the light doesn't flicker.
                    property string glow: window.session.thumbnail
                    readonly property string latest: window.session.thumbnail
                    onLatestChanged: rest.restart()
                    Timer {
                        id: rest
                        interval: 250
                        onTriggered: film.glow = film.latest
                    }
                    // The open photo grows out of the button to its own size.
                    readonly property real grown: filmFrame.opening ? 1 - Math.pow(1 - filmFrame.part(60, 200), 3) : 1
                    visible: window.strip && !window.shortWindow && !window.session.folderPending && !window.session.folderDenied && window.offerStep !== "waiting"
                    x: Math.round((dock.width - width) / 2) - filmFrame.x
                    width: stride * Math.max(1, Math.min(count, 2 * neighbors + 1))
                    height: 42
                    // Keep the selection centered across grid and filmstrip visibility changes.
                    model: window.session.photos
                    currentIndex: window.session.index
                    orientation: ListView.Horizontal
                    // Load two strips ahead on each side, so photos are ready when a swipe brings them in.
                    cacheBuffer: scrolls ? 2 * width : 0
                    interactive: false
                    keyNavigationEnabled: false
                    // A strip that fits the folder keeps each photo in its own slot instead of centering the selection.
                    preferredHighlightBegin: scrolls ? (width - stride) / 2 : currentIndex * stride
                    preferredHighlightEnd: preferredHighlightBegin + stride
                    highlightRangeMode: ListView.StrictlyEnforceRange
                    highlightMoveDuration: window.session.reducedMotion || filmFrame.time === 0 ? 0 : 180
                    highlightMoveVelocity: -1
                    Accessible.name: qsTr("Filmstrip")
                    delegate: Thumbnail {
                        id: tile
                        readonly property int away: index - window.session.index
                        readonly property real aside: Math.sign(away) * film.stride * dock.parted
                        readonly property real place: x - film.contentX + aside
                        readonly property real outside: Math.max(-place, place + width - film.width) / film.stride - film.growth
                        readonly property real room: dock.parted > 0 ? Math.max(0, Math.min(1, 1 - outside)) : 1
                        arriving: arrivals.running && !window.session.reducedMotion
                        transform: Translate {
                            x: tile.selected ? 0 : tile.aside
                        }
                        PhotoBack {
                            visible: tile.arrived < 1
                            photo: visible ? film.glow.replace("thumbnails/", "thumbnails/quick-") : ""
                            framed: false
                            stride: film.stride
                            slots: 2 * film.neighbors + 1
                            // Stays in place while the photos pass through it.
                            slot: (tile.x - film.contentX) / film.stride - (slots - 1) / 2
                            x: tile.leftInset
                            y: tile.topInset
                            z: -2
                            width: tile.width - tile.leftInset - tile.rightInset
                            height: tile.height - tile.topInset - tile.bottomInset
                        }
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
                        visible: !film.scrolls || distance < film.neighbors + .5
                        width: film.stride
                        height: film.height
                        z: lift > 0 ? 2 : selected ? 1 : 0
                        leftInset: (selected ? 4 - 6 * film.grown : 4) - 9 * lift
                        rightInset: leftInset
                        topInset: (selected ? 5 - 5 * film.grown : 5) - 18 * lift
                        bottomInset: (selected ? 5 - 5 * film.grown : 5) + 6 * lift
                        small: true
                        hoverEnabled: true
                        opacity: selected ? Math.max(0, 1 - dock.parted) : room * (.76 + .24 * lift)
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
                            const pixels = event.pixelDelta;
                            const trackpad = pixels.x || pixels.y;
                            // A swipe glides on only if it began here, not over the photo.
                            if ((event.phase === Qt.ScrollMomentum && !reset.running) || panGesture.active || pinch.active)
                                return;
                            if (!trackpad && cooldown.running)
                                return;
                            const delta = trackpad ? pixels : event.angleDelta;
                            const amount = Math.abs(delta.x) > Math.abs(delta.y) ? delta.x : delta.y;
                            travel = travel * amount < 0 ? amount : travel + amount;
                            reset.restart();
                            const photos = Math.trunc(travel / 32);
                            if (!photos)
                                return;
                            window.session.step(trackpad ? -photos : -Math.sign(photos));
                            travel = trackpad ? travel - 32 * photos : 0;
                            cooldown.start();
                        }
                    }
                }
            }

            FolderOffer {
                id: folderOffer
                objectName: "seeTheRest"
                visible: filmFrame.opening || (window.session.folderDenied && !window.session.folderPending)
                enabled: !filmFrame.opening
                x: filmFrame.opening ? filmFrame.leftEdge : (dock.width - width) / 2
                width: filmFrame.opening ? filmFrame.rightEdge - filmFrame.leftEdge : implicitWidth
                y: (window.narrow && window.strip && !window.shortWindow ? 40 : dock.height / 2) - height / 2
                photo: visible ? window.session.thumbnail : ""
                stride: film.stride
                sides: Math.max(0, film.neighbors - 1)
                animate: !window.session.reducedMotion
                opening: filmFrame.opening
                opacity: opening ? filmFrame.part(0, 80) * (1 - filmFrame.part(400, 160)) : 1
                glass: opening ? 1 - filmFrame.part(60, 200) : 1
                rim: opening ? .2 + .3 * filmFrame.part(60, 160) : .2
                onClicked: {
                    window.session.askForFolder();
                    stage.forceActiveFocus();
                }
            }

            DefaultOffer {
                id: defaultOffer
                objectName: "defaultOffer"
                x: Math.max(window.edge, Math.min(dock.width - window.edge - width, (dock.width - width) / 2 - (film.visible ? film.width / 2 - film.preferredHighlightBegin - film.stride / 2 : 0)))
                y: (film.visible ? filmFrame.y + film.height / 2 : dock.rowCenter) - height / 2
                thumbnail: window.session.thumbnail
                format: window.defaultViewer?.offerFormat ?? ""
                formats: window.defaultViewer?.formats ?? []
                step: window.offerStep
                parted: dock.parted
                stride: film.stride
                onAccepted: format => {
                    window.defaultViewer.acceptOffer(format);
                    stage.forceActiveFocus();
                }
                onClosed: {
                    window.defaultViewer.closeOffer();
                    stage.forceActiveFocus();
                }
            }

            Row {
                id: toolbar
                visible: !window.session.folderPending && !window.session.folderDenied && window.offerStep !== "waiting"
                opacity: filmFrame.part(0, filmFrame.opening ? 100 : 160)
                // Previous and next sit at the filmstrip's ends, or side by side when it is hidden or above.
                x: (dock.width - width) / 2
                y: dock.rowCenter - height / 2
                spacing: film.visible && !dock.stacked ? 3 * film.stride + (film.width - 3 * film.stride) * filmFrame.spread + 2 * film.growth * film.stride + 16 : defaultOffer.visible && !dock.stacked ? defaultOffer.width + 16 : 4
                StepButton {
                    direction: -1
                }
                StepButton {
                    direction: 1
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

        Timer {
            id: offerDelay
            interval: 2000
            running: !!window.defaultViewer && photo.visible && photo.status === Image.Ready && !window.zoomed && !window.session.playing && !window.modalOpen && !window.session.error && !window.session.folderPending && !window.session.folderDenied && !window.session.folderAccessAsked
            onTriggered: window.defaultViewer.offerFor(window.currentPath)
        }
        DropArea {
            id: drop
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
                visible: parent.containsDrag && !emptyViewer.visible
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

    component PlayButton: PhotoButton {
        visible: window.hasPhoto && !window.grid
        enabled: window.session.count > 1
        glyph: window.session.playing ? "pause-outline" : "play-outline"
        glyphSize: window.cornerGlyph
        hint: window.session.playing ? qsTr("Pause slideshow") : qsTr("Start slideshow")
        keyLabel: qsTr("Space")
        onClicked: window.session.togglePlay()
    }

    // shortcut: macOS only; Windows needs a DataTransferManager share sheet before it shows there.
    component ShareButton: PhotoButton {
        id: shareButton
        visible: Qt.platform.os === "osx" && window.hasPhoto && !window.grid
        glyph: "share"
        glyphSize: window.cornerGlyph
        hint: qsTr("Share")
        onClicked: window.session.share(window, shareButton.mapToItem(null, 0, 0, width, height))
    }

    component FavoriteButton: PhotoButton {
        visible: window.hasPhoto && !window.grid
        glyph: window.session.favorite ? "liked" : "star"
        glyphSize: window.cornerGlyph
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
        glyphSize: window.cornerGlyph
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
                visible: !window.grid && window.session.pair !== ""
                text: qsTr("Switch RAW / %1").arg(window.session.pair)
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
