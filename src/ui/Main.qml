pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Dialogs as Dialogs
import ShotView

ApplicationWindow {
    id: window

    required property var session
    property var defaultViewer: null
    property var openIn: null
    property var finderGuide: null
    property var placeMap: null
    readonly property string offerStep: photo.visible && !session.playing ? defaultViewer?.offer ?? "" : ""
    readonly property bool nativeMenus: Qt.platform.os === "osx"
    // Play, share, star, × and the step arrows are drawn to one 20-unit box, so one size matches all.
    readonly property int cornerGlyph: 18
    readonly property string currentPath: session.path
    // Help opened a lesson. The open photo, its controls and its keys wait behind it.
    property bool learning: false
    readonly property bool hasPhoto: currentPath !== "" && !learning
    readonly property bool zoomed: view.scale > view.fitScale
    property bool fitToScreen: false
    readonly property bool covering: zoomed || view.immersive || view.repositioned
    readonly property bool compact: width <= 990
    readonly property bool narrow: width <= 740
    readonly property bool shortWindow: height <= 530
    readonly property int edge: narrow ? 14 : Math.max(18, Math.min(46, width * .0235))
    readonly property bool modalOpen: collections.visible || options.visible || asking || files.visible || folders.visible || settings.visible || about.visible || appList.visible
    readonly property string trashLabel: Qt.platform.os === "windows" ? qsTr("Move to Recycle Bin") : qsTr("Move to Trash")
    property bool grid: false
    // The photo's details stand beside it. A small window has room for them only below.
    property bool info: false
    readonly property bool infoShown: info && hasPhoto && !grid
    readonly property bool infoBelow: width < 900 && height >= 620
    readonly property bool infoBeside: infoShown && !infoBelow
    readonly property int infoGap: narrow ? 24 : 56
    // The photo that waits for a yes before it goes to the Trash.
    property string trashTarget
    // The app that waits until an unsaved rotation is settled.
    property string openTarget
    // A copy just worked, and the filmstrip says so.
    readonly property bool copied: copiedTimer.running
    // A photo just went to the Trash, and the filmstrip offers it back.
    property bool justTrashed: false
    readonly property bool tourReady: !!finderGuide && !session.busy
    readonly property bool asking: trashTarget !== "" || openTarget !== ""
    property MacMenuBar nativeMenu
    readonly property bool stripOnOpen: session.filmstripOnOpen
    property bool strip: stripOnOpen
    onStripOnOpenChanged: strip = stripOnOpen

    function pause() {
        if (session.playing)
            session.togglePlay();
    }

    function switchGrid() {
        if (learning)
            return;
        pause();
        if (asking)
            answerTrash(false);
        view.fit();
        info = false;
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
        info = false;
        settings.following = true;
        settings.open();
    }

    function showShortcuts() {
        settings.go(settings.all.length - 1);
        showSettings();
    }

    function startLesson(lesson: int) {
        if (!tourReady)
            return;
        pause();
        learning = true;
        emptyViewer.go(lesson);
        learning = emptyViewer.lesson > 0;
        stage.forceActiveFocus();
    }

    function showAbout() {
        pause();
        about.open();
    }

    function toggleFit() {
        if (hasPhoto && !grid && !session.playing)
            fitToScreen = !fitToScreen;
        if (fitToScreen)
            info = false;
    }

    function askForTrash() {
        if (!hasPhoto || !session.imageSource || session.busy || grid)
            return;
        pause();
        if (!session.confirmTrash) {
            session.trash();
            return;
        }
        defaultViewer?.closeOffer();
        justTrashed = false;
        trashTarget = currentPath;
    }

    function answerTrash(yes: bool) {
        const target = trashTarget;
        trashTarget = "";
        openTarget = "";
        stage.forceActiveFocus();
        if (yes && target === currentPath && !session.busy)
            session.trash();
    }

    function showApps() {
        if (!openIn || !hasPhoto || grid)
            return;
        pause();
        info = false;
        appList.open();
    }

    function openInUsual() {
        if (openIn?.usual.id)
            openInApp(openIn.usual.id);
        else
            showApps();
    }

    // The first app picked becomes the usual one.
    function openInApp(id: string) {
        appList.close();
        pause();
        if (!openIn.usual.id)
            openIn.makeUsual(id);
        if (!session.rotation) {
            openIn.open(id);
            return;
        }
        defaultViewer?.closeOffer();
        openTarget = id;
    }

    function answerRotation(save: bool) {
        const target = openTarget;
        openTarget = "";
        stage.forceActiveFocus();
        if (save)
            session.save();
        // A rotation that couldn't be saved has its own message.
        if (target && !(save && session.rotation))
            openIn.open(target);
    }

    function showInfo() {
        pause();
        fitToScreen = false;
        if (!info)
            view.fit();
        info = !info;
        stage.forceActiveFocus();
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
        photo.leave();
        if (offerDelay.running)
            offerDelay.restart();
        // The question names the format of the photo that was open.
        if (defaultViewer?.offer === "ask")
            defaultViewer.closeOffer();
        if (!session.playing || view.repositioned)
            view.fit();
        if (options.visible)
            options.close();
        if (asking)
            answerTrash(false);
        copiedNote.clear();
        justTrashed = false;
    }
    onZoomedChanged: {
        session.zoomed(zoomed);
        if (zoomed)
            info = false;
    }

    Connections {
        target: window.session
        function onViewerRequested() {
            window.grid = false;
            window.strip = window.session.filmstripOnOpen;
            window.trashTarget = "";
            window.openTarget = "";
            window.info = false;
            options.close();
            collections.close();
            view.fit();
            stage.forceActiveFocus();
        }
        function onTrashed() {
            window.defaultViewer?.closeOffer();
            window.justTrashed = true;
        }
        function onCopied() {
            copiedTimer.restart();
        }
        function onFolderRevealed() {
            if (film.visible) {
                reveal.restart();
                film.forceLayout(); // Puts the open photo in its place before the first frame.
            }
        }
    }

    Timer {
        id: copiedTimer
        interval: 1500
    }

    Binding {
        target: window.openIn
        property: "photo"
        value: window.currentPath
        when: !!window.openIn
    }

    Binding {
        target: window.finderGuide
        property: "watching"
        value: emptyViewer.visible && !window.learning && !window.modalOpen
        when: !!window.finderGuide
    }

    Binding {
        target: window.finderGuide
        property: "viewer"
        value: Qt.rect(window.x, window.y, window.width, window.height)
        when: !!window.finderGuide
    }

    Connections {
        target: window.openIn
        function onChosen(id) {
            window.openInApp(id);
        }
        function onFailed(name) {
            window.session.openInFailed(name);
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
        aside: !window.infoShown ? Qt.size(0, 0) : window.infoBelow ? Qt.size(0, details.height + 20) : Qt.size(details.width + view.sideMargin + window.infoGap, 0)
        pinned: window.modalOpen || window.grid || !window.hasPhoto || topBar.held || playBar.held || closeBar.held || dock.held
    }

    Dialogs.FileDialog {
        id: files
        objectName: "openPhotoDialog"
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
        // Its many panes move with the photo. While closed, that would slow every step and zoom.
        property bool following: false
        onClosed: following = false
        session: window.session
        defaultViewer: window.defaultViewer
        animate: !window.session.reducedMotion
        picture: emptyViewer.visible ? emptyViewer.photo : window.session.imageSource
        turn: emptyViewer.visible ? 0 : view.rotation
        top: window.nativeMenus ? Math.max(view.nativeMenuInset, 28) : 0
        row: dock.y + filmFrame.y + film.height / 2
        photos: emptyViewer.visible ? emptyViewer.photos : [-5, -3, 0, 3, 5].map(away => {
            const count = window.session.count;
            return count ? window.session.thumbnailAt((window.session.index + away + 5 * count) % count) : "";
        })
        whole: {
            if (!following)
                return Qt.rect(0, 0, 0, 0);
            if (emptyViewer.visible)
                return emptyViewer.area;
            const turned = view.rotation % 180 !== 0;
            const width = turned ? photo.height : photo.width;
            const height = turned ? photo.width : photo.height;
            return Qt.rect(photo.centerX - width / 2, photo.centerY - height / 2, width, height);
        }
        area: {
            if (!following)
                return Qt.rect(0, 0, 0, 0);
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
        color: window.session.playing ? "black" : Qt.rgba(0.051, 0.055, 0.075, (window.infoShown ? 100 : window.session.dim) / 100)
        Behavior on color {
            enabled: !window.session.reducedMotion
            ColorAnimation {
                duration: 250
            }
        }

        Keys.onPressed: event => {
            if (window.asking && event.key === Qt.Key_Escape) {
                window.answerTrash(false);
                event.accepted = true;
                return;
            }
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
                else if (window.infoShown)
                    window.info = false;
                else if (emptyViewer.lesson)
                    emptyViewer.endTour();
                else if (window.justTrashed)
                    window.justTrashed = false;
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
                window.showShortcuts();
                break;
            case Qt.Key_Left:
            case Qt.Key_Right:
                {
                    const direction = event.key === Qt.Key_Right ? 1 : -1;
                    if (emptyViewer.lesson)
                        emptyViewer.go(emptyViewer.lesson + direction);
                    else if (window.zoomed)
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
                case Qt.Key_E:
                    if (event.modifiers & Qt.ShiftModifier)
                        window.showApps();
                    else if (!event.isAutoRepeat)
                        window.openInUsual();
                    break;
                case Qt.Key_H:
                    window.session.toggleFavorite();
                    break;
                case Qt.Key_I:
                    window.showInfo();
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

        // The open photo's soft colors, behind it and its details. The next photo's cross over them.
        Item {
            id: colors
            objectName: "infoColors"
            readonly property string picture: window.infoShown && !window.session.playing ? window.session.thumbnail.replace("thumbnails/", "thumbnails/soft/") : ""
            // False in a rush and with reduced motion: the colors change at once.
            property bool cross: false
            function show() {
                if (!picture || picture === soft.source.toString())
                    return;
                fade.stop();
                const crosses = cross && soft.status === Image.Ready;
                softLast.source = crosses ? soft.source : "";
                soft.opacity = crosses ? 0 : 1;
                soft.source = picture;
                if (crosses && soft.status === Image.Ready)
                    fade.start();
            }
            // Later, when leaving the last photo has said whether this is a rush.
            onPictureChanged: Qt.callLater(show)
            onVisibleChanged: {
                if (!visible) {
                    cross = false;
                    soft.source = softLast.source = "";
                }
            }
            anchors.fill: parent
            visible: opacity > 0
            opacity: picture ? 1 : 0
            Behavior on opacity {
                enabled: !window.session.reducedMotion
                NumberAnimation {
                    duration: 220
                }
            }
            Image {
                id: softLast
                objectName: "softLast"
                anchors.fill: parent
                visible: soft.opacity < 1
            }
            Image {
                id: soft
                objectName: "softPhoto"
                anchors.fill: parent
                retainWhileLoading: true
                onStatusChanged: {
                    if (status === Image.Ready && opacity === 0)
                        fade.start();
                }
                NumberAnimation on opacity {
                    id: fade
                    running: false
                    from: 0
                    to: 1
                    duration: 240
                }
            }
            // Darkens the colors for the white text. A photo without colors leaves the flat backdrop.
            Rectangle {
                anchors.fill: parent
                visible: soft.implicitWidth > 1 || (softLast.visible && softLast.implicitWidth > 1)
                gradient: Gradient {
                    orientation: Gradient.Horizontal
                    GradientStop {
                        position: 0
                        color: "#80090a0d"
                    }
                    GradientStop {
                        position: .6
                        color: "#85090a0d"
                    }
                    GradientStop {
                        position: 1
                        color: "#8a090a0d"
                    }
                }
            }
        }

        // The last photo stays under the next one while its details are open. If one stands and the other lies,
        // the next one is laid on top from the side the browsing goes to. Otherwise it takes over at once.
        Image {
            id: last
            property bool wide
            // True until the open photo has taken over.
            property bool holding: false
            property int index
            function release() {
                holding = false;
                source = photo.source;
            }
            objectName: "lastPhoto"
            visible: holding && !window.grid && (window.session.busy || lay.running)
            opacity: {
                const gone = Math.max(0, Math.min(1, (photo.laid - .1) / .75));
                return 1 - gone * gone * (3 - 2 * gone);
            }
            Accessible.ignored: true
        }
        Image {
            id: photo
            property real centerX: view.center.x
            property real centerY: view.center.y
            ZoomMotion on centerX {}
            ZoomMotion on centerY {}
            ZoomMotion on width {}
            // From 0 to 1 while this photo is laid on the last one.
            property real laid: 1
            property int side: 1
            readonly property bool sized: view.source.width > 0
            function leave() {
                lay.stop();
                window.placeMap?.rest();
                details.calm = !pace.running;
                colors.cross = details.calm && !window.session.reducedMotion;
                last.holding = window.infoShown && !pace.running && !window.session.reducedMotion && width > 0;
                pace.restart();
                laid = last.holding ? 0 : 1;
                side = Math.sign(window.session.index - last.index);
                last.index = window.session.index;
                last.x = centerX - width / 2;
                last.y = y;
                last.width = width;
                last.height = height;
                last.rotation = rotation;
                last.wide = rotation % 180 === 0 ? width > height : height > width;
                if (!window.currentPath)
                    last.source = "";
            }
            onSourceChanged: {
                if (source.toString() && !last.holding)
                    last.source = source;
            }
            onSizedChanged: {
                if (!sized || !last.holding)
                    return;
                const size = window.session.imageSize;
                if (last.wide !== (window.session.rotation % 180 === 0 ? size.width > size.height : size.height > size.width)) {
                    lay.start();
                } else {
                    laid = 1;
                    last.release();
                }
            }
            // Photos that follow each other faster change at once.
            Timer {
                id: pace
                interval: lay.duration
            }
            NumberAnimation {
                id: lay
                target: photo
                property: "laid"
                from: 0
                to: 1
                duration: 260
                onFinished: last.release()
            }
            objectName: "mainPhoto"
            visible: !window.grid && window.hasPhoto && (status === Image.Ready || status === Image.Loading)
            retainWhileLoading: true
            source: window.session.imageSource
            width: Math.max(0, view.source.width * view.scale)
            height: view.source.width > 0 ? width * view.source.height / view.source.width : 0
            opacity: Math.min(1, laid / .22)
            x: centerX - width / 2 + side * 48 * Math.pow(1 - laid, 3)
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
                enabled: !window.learning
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
                        movingPhoto = !swipe && !window.infoShown && stage.overImage(centroid.pressPosition.x, centroid.pressPosition.y);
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
                        emptyViewer.pressed();
                        stage.forceActiveFocus();
                        onPhoto = stage.overImage(point.position.x, point.position.y);
                    }
                }
                onTapped: (eventPoint, button) => {
                    if (window.asking)
                        return window.answerTrash(false);
                    if (emptyViewer.leaveByClick()) {
                        onPhoto = false; // Its second click doesn't zoom the photo that is back.
                        return;
                    }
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
            anchors.horizontalCenterOffset: view.center.x - parent.width / 2
            waiting: window.session.busy && !photo.visible && !window.grid
            animate: !window.session.reducedMotion
        }

        EmptyViewer {
            id: emptyViewer
            visible: !window.session.busy && !window.hasPhoto && (window.learning || !window.session.favoritesOnly)
            anchors.fill: parent
            menuInset: view.nativeMenuInset
            row: dock.y + filmFrame.y + film.height / 2
            wordless: settings.visible
            covered: window.modalOpen
            dropping: drop.containsDrag
            session: window.session
            guide: window.finderGuide
            animate: !window.session.reducedMotion
            onOpenRequested: window.openPhoto()
            onLessonChanged: {
                if (!lesson)
                    window.learning = false;
            }
            onFocusLeft: stage.forceActiveFocus()
        }

        Column {
            visible: !window.session.busy && !window.learning && (window.hasPhoto ? !window.grid && !window.session.imageSource && !window.session.error : window.session.favoritesOnly)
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
            shown: window.nativeMenus && requested && window.hasPhoto && !window.grid && !settings.visible && !window.infoShown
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
                Item {
                    id: openInPlace
                    visible: !!window.openIn && window.hasPhoto && !window.grid
                    // Always as wide, so nothing moves when the arrow appears.
                    width: 54
                    height: 36
                    HoverHandler {
                        id: openInHover
                    }
                    PhotoButton {
                        objectName: "openInButton"
                        readonly property string app: window.openIn?.usual.id ?? ""
                        glyph: app ? "" : "app"
                        glyphSize: window.cornerGlyph
                        readonly property string label: window.openIn?.usual.name ?? qsTr("Open in")
                        // The list opens where the hint would be.
                        hint: appList.visible ? "" : label
                        keyLabel: qsTr("E")
                        Accessible.name: app ? qsTr("Open in %1 (E)").arg(label) : qsTr("Open in (E)")
                        onClicked: window.openInUsual()
                        Image {
                            objectName: "openInIcon"
                            anchors.centerIn: parent
                            source: parent.app ? "image://apps/" + parent.app : ""
                            sourceSize: Qt.size(20, 20)
                            asynchronous: true
                        }
                    }
                    PhotoButton {
                        objectName: "openInMore"
                        visible: !!window.openIn?.usual.id
                        x: 36
                        width: 18
                        opacity: openInHover.hovered || visualFocus || appList.visible ? 1 : 0
                        glyph: "down"
                        glyphSize: 10
                        hint: appList.visible ? "" : qsTr("Open in")
                        Accessible.name: qsTr("Open in another app (⇧E)")
                        keyLabel: qsTr("⇧E")
                        onClicked: window.showApps()
                    }
                }
            }
        }

        // macOS has no viewer header, so favorite and close sit below where the menu bar appears.
        Bar {
            id: closeBar
            // Preferences and the details have their own ×. Beside Finder, a click only comes back.
            shown: window.nativeMenus && requested && !settings.visible && !window.infoShown && !emptyViewer.guiding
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

            // The filmstrip and its buttons share the photo's center line beside its details.
            readonly property real room: width - (window.infoBeside ? details.width + window.infoGap : 0)
            property real shift: (width - room) / 2
            readonly property real center: width / 2 - shift
            ZoomMotion on shift {}

            width: parent.width
            height: view.dockHeight
            anchors.bottom: parent.bottom
            side: Viewport.Bottom
            // Stays while it asks about the default viewer, even when the pointer rests.
            // Preferences puts its own frames in the filmstrip's place.
            shown: !window.grid && window.hasPhoto && !settings.visible && (requested || window.asking || window.copied || window.justTrashed || (window.offerStep && !window.zoomed))
            // Places the filmstrip moves aside for a question.
            property real parted: window.asking ? trashOffer.spread : window.copied ? 1 : window.justTrashed ? trashedNote.spread : window.offerStep === "ask" ? defaultOffer.spread : window.offerStep ? 1 : 0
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
                    return dock.center + side * (button + (film.width / 2 - 4 - empty - button) * spread);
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
                x: opening ? leftEdge - 6 * part(400, 160) : Math.round(dock.center - width / 2)
                y: (dock.stacked ? 40 : dock.rowCenter) - height / 2

                ListView {
                    id: film
                    objectName: "filmstrip"
                    readonly property int stride: window.compact ? 48 : 56
                    // Room for previous or next beside the strip.
                    readonly property int sideSpace: dock.stacked ? 0 : 52
                    // The strip grows with the window: up to two-thirds of it beside the arrows, or the full width above them.
                    readonly property real availableWidth: Math.min(dock.room - 2 * window.edge, dock.stacked ? dock.width : dock.width * 2 / 3) - 2 * sideSpace
                    readonly property int neighbors: Math.max(0, Math.floor((availableWidth / stride - 1) / 2))
                    // A folder that fits shows every photo in a strip just its size; a longer one scrolls.
                    readonly property bool scrolls: count > 2 * neighbors + 1
                    // A strip that fits the folder grows as it parts. A longer one loses its outer photos instead.
                    readonly property real growth: scrolls ? 0 : Math.min(dock.parted, Math.max(0, Math.floor((dock.room - 2 * window.edge - 2 * sideSpace - width) / 2 / stride)))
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
                    x: Math.round(dock.center - width / 2) - filmFrame.x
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
                visible: !window.asking && !window.copied && !window.justTrashed && (filmFrame.opening || (window.session.folderDenied && !window.session.folderPending))
                enabled: !filmFrame.opening
                x: filmFrame.opening ? filmFrame.leftEdge : dock.center - width / 2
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
                x: Math.max(window.edge, Math.min(dock.room - window.edge - width, dock.center - width / 2 - (film.visible ? film.width / 2 - film.preferredHighlightBegin - film.stride / 2 : 0)))
                y: (film.visible ? filmFrame.y + film.height / 2 : dock.rowCenter) - height / 2
                thumbnail: window.session.thumbnail
                format: window.defaultViewer?.offerFormat ?? ""
                // A copy during the question borrows its place for a moment.
                step: window.copied || window.justTrashed ? "" : window.offerStep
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

            CopiedNote {
                id: copiedNote
                objectName: "copiedNote"
                x: trashOffer.x + (trashOffer.width - width) / 2
                y: defaultOffer.y
                thumbnail: window.session.thumbnail
                shown: window.copied
                covered: window.asking || defaultOffer.visible
                parted: dock.parted
                stride: film.stride
                onClosed: copiedTimer.stop()
            }

            TrashedNote {
                id: trashedNote
                objectName: "trashedNote"
                x: trashOffer.x + (trashOffer.width - width) / 2
                y: defaultOffer.y
                thumbnail: window.session.thumbnail
                shown: window.justTrashed && !window.copied && !window.asking
                parted: dock.parted
                stride: film.stride
                onAccepted: {
                    window.justTrashed = false;
                    window.session.undoTrash();
                    stage.forceActiveFocus();
                }
                onClosed: {
                    window.justTrashed = false;
                    stage.forceActiveFocus();
                }
            }

            TrashOffer {
                id: trashOffer
                objectName: "trashOffer"
                x: Math.max(window.edge, Math.min(dock.room - window.edge - width, defaultOffer.x + (defaultOffer.width - width) / 2))
                y: defaultOffer.y
                thumbnail: window.session.thumbnail
                target: window.trashTarget
                parted: dock.parted
                stride: film.stride
                onAccepted: window.answerTrash(true)
                onClosed: window.answerTrash(false)
            }

            RotationOffer {
                id: rotationOffer
                objectName: "rotationOffer"
                x: trashOffer.x
                y: defaultOffer.y
                thumbnail: window.session.thumbnail
                target: window.openTarget
                canSave: window.session.canSave
                parted: dock.parted
                stride: film.stride
                onAccepted: save => window.answerRotation(save)
                onClosed: window.answerTrash(false)
            }

            Row {
                id: toolbar
                visible: !window.session.folderPending && !window.session.folderDenied && window.offerStep !== "waiting"
                opacity: filmFrame.part(0, filmFrame.opening ? 100 : 160)
                // Previous and next sit at the filmstrip's ends, or side by side when it is hidden or above.
                x: dock.center - width / 2
                y: dock.rowCenter - height / 2
                spacing: film.visible && !dock.stacked ? 3 * film.stride + (film.width - 3 * film.stride) * filmFrame.spread + 2 * film.growth * film.stride + 16 : (defaultOffer.visible || copiedNote.visible || trashedNote.visible || trashOffer.visible || rotationOffer.visible) && !dock.stacked ? (trashOffer.visible ? trashOffer : rotationOffer.visible ? rotationOffer : defaultOffer).width + 16 : 4
                StepButton {
                    direction: -1
                }
                StepButton {
                    direction: 1
                }
            }
        }
        PhotoDetails {
            id: details
            objectName: "photoInfo"
            shown: window.infoShown
            details: window.session.details
            camera: window.session.camera
            place: window.session.place
            region: window.session.region
            map: window.placeMap
            maps: window.session.maps
            gap: window.infoGap
            tone: window.infoShown ? window.session.thumbnail.replace("thumbnails/", "thumbnails/frame-") : ""
            animate: !window.session.reducedMotion
            compact: window.height < 860
            below: window.infoBelow
            header: window.nativeMenus || below ? 0 : view.headerHeight
            width: below ? Math.min(stage.width - 48, 560) : Math.min(360, stage.width * (window.narrow ? .45 : .36))
            height: below ? Math.min(340, stage.height * .45) : stage.height
            x: below ? (stage.width - width) / 2 : stage.width - view.sideMargin - width
            y: below ? stage.height - view.dockHeight - 10 - height : 0
            onFocusLeft: stage.forceActiveFocus()
            onClosed: {
                window.info = false;
                stage.forceActiveFocus();
            }
        }

        Toast {
            id: toast
            objectName: "toast"
            message: window.session.error
            action: window.session.errorAction
            animate: !window.session.reducedMotion
            anchors.horizontalCenter: parent.horizontalCenter
            y: Math.max(10, (emptyViewer.lesson ? emptyViewer.stripTop : Math.min(stage.height - view.dockHeight, emptyViewer.visible ? emptyViewer.room.bottom : stage.height)) - 24 - height)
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
            running: !!window.defaultViewer && photo.visible && photo.status === Image.Ready && !window.zoomed && !window.session.playing && !window.modalOpen && !window.session.error && !window.session.folderReading && !window.session.folderDenied && !window.session.folderAccessAsked
            onTriggered: window.defaultViewer.offerFor(window.currentPath)
        }
        DropArea {
            id: drop
            anchors.fill: parent
            enabled: !window.modalOpen
            onEntered: drag => drag.accepted = drag.hasUrls
            onDropped: drop => {
                if (drop.hasUrls) {
                    // Finder is still in front, and the photo would open behind it.
                    window.raise();
                    window.requestActivate();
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

    OpenInList {
        id: appList
        objectName: "openInList"
        x: playBar.x + openInPlace.x
        y: playBar.y + playBar.height + 6
        room: window.height - y
        apps: window.openIn?.apps ?? []
        usual: window.openIn?.usual.id ?? ""
        thumbnail: window.session.thumbnail
        animate: !window.session.reducedMotion
        onPicked: id => window.openInApp(id)
        onPreferred: id => window.openIn.makeUsual(id)
        onOtherRequested: {
            close();
            window.openIn.chooseOther(window);
        }
        onClosed: {
            if (!window.asking)
                stage.forceActiveFocus();
        }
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

    // Not the system's message box, which can't hold links.
    Panel {
        id: about
        x: (window.width - width) / 2
        y: (window.height - height) / 2
        width: 340
        padding: 24
        contentItem: Column {
            spacing: 6
            Caption {
                text: "ShotView"
                font.pixelSize: 20
                font.weight: Font.DemiBold
                Accessible.role: Accessible.Heading
            }
            Caption {
                text: qsTr("A desktop viewer for local photos.")
                bottomPadding: 12
            }
            Flow {
                objectName: "aboutSources"
                width: parent.width
                Repeater {
                    model: [
                        {
                            kind: qsTr("Maps: "),
                            name: "OpenFreeMap",
                            link: "https://openfreemap.org/",
                            end: ", "
                        },
                        {
                            name: "© OpenMapTiles",
                            link: "https://openmaptiles.org/",
                            end: ", "
                        },
                        {
                            name: "© OpenStreetMap",
                            link: "https://www.openstreetmap.org/copyright",
                            end: ". "
                        },
                        {
                            kind: qsTr("Land: "),
                            name: "Mapterhorn",
                            link: "https://mapterhorn.com/attribution",
                            end: ". "
                        },
                        {
                            kind: qsTr("Regions: "),
                            name: "Natural Earth",
                            link: "https://www.naturalearthdata.com/about/terms-of-use/",
                            end: "."
                        }
                    ]
                    delegate: Row {
                        id: source
                        required property var modelData
                        Small {
                            text: source.modelData.kind ?? ""
                        }
                        AbstractButton {
                            id: link
                            objectName: "aboutLink"
                            text: source.modelData.name
                            focusPolicy: Qt.TabFocus
                            Accessible.role: Accessible.Link
                            onClicked: Qt.openUrlExternally(source.modelData.link)
                            Keys.onReturnPressed: click()
                            Keys.onEnterPressed: click()
                            contentItem: Small {
                                text: link.text
                                color: "white"
                                font.underline: true
                            }
                            background: Rectangle {
                                visible: link.visualFocus
                                color: "transparent"
                                border.color: "white"
                            }
                            HoverHandler {
                                cursorShape: Qt.PointingHandCursor
                            }
                        }
                        Small {
                            text: source.modelData.end
                        }
                    }
                }
            }
        }
    }

    component Small: Text {
        color: "#bcffffff"
        font.pixelSize: 12
        textFormat: Text.PlainText
        lineHeight: 18
        lineHeightMode: Text.FixedHeight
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
                    window.showInfo();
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
                    window.showShortcuts();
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
}
