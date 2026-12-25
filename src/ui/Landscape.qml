import QtQuick

// One photo with a giant word standing behind its horizon.
Item {
    id: landscape

    required property var scene
    // The word starts this far below its place, and rises to it.
    required property real sink
    required property bool animate
    required property bool wordless
    // Replaces the scene's own words while a photo is dragged over.
    property string word
    readonly property bool ready: photo.status === Image.Ready
    readonly property string typeface: Qt.platform.os === "osx" ? "Avenir Next" : "Segoe UI"

    Behavior on sink {
        enabled: landscape.animate
        NumberAnimation {
            duration: 550
            easing.type: Easing.OutQuint
        }
    }

    Image {
        id: photo
        anchors.fill: parent
        source: landscape.scene.photo
        sourceSize.width: Math.min(2000, Math.ceil(width * Screen.devicePixelRatio))
        fillMode: Image.PreserveAspectCrop
        asynchronous: true
    }
    Rectangle {
        anchors.fill: parent
        gradient: Gradient {
            GradientStop {
                position: 0
                color: landscape.scene.shade[0]
            }
            GradientStop {
                position: landscape.scene.shade[2]
                color: landscape.scene.shade[1]
            }
            GradientStop {
                position: landscape.scene.shade[3]
                color: "transparent"
            }
        }
    }

    Canvas {
        id: letters

        // Letters stand a little apart, as in the rest of ShotView's capitals.
        function write(context: var, text: string, size: real, track: real, baseline: real) {
            context.font = "bold " + size + "px '" + landscape.typeface + "'";
            const advance = i => context.measureText(text.slice(i, i + 2)).width - context.measureText(text.slice(i + 1, i + 2)).width + track;
            let wide = -track;
            for (let i = 0; i < text.length; ++i)
                wide += advance(i);
            const fit = Math.min(1, 1040 / wide);
            context.save();
            context.translate(540 - wide * fit / 2, baseline);
            context.scale(fit, fit);
            for (let i = 0, x = 0; i < text.length; x += advance(i++))
                context.fillText(text[i], x, 0);
            context.restore();
        }

        width: parent.width
        height: parent.height * .8
        opacity: landscape.wordless ? 0 : 1
        Behavior on opacity {
            enabled: landscape.animate
            NumberAnimation {
                duration: 250
            }
        }
        onPaint: {
            const scene = landscape.scene;
            const context = getContext("2d");
            context.reset();
            context.scale(landscape.width / 1080, landscape.width / 1080);
            const own = !landscape.word;
            const word = landscape.word || scene.word;
            const size = own ? scene.size : 316;
            const track = scene.track ?? 4;
            const base = scene.base + (own ? 0 : 34) + landscape.sink;
            context.fillStyle = "white";
            write(context, word, size, track, base);
            if (own && scene.over)
                write(context, scene.over, scene.overSize, track, scene.overBase + landscape.sink);

            // The mountains stand in front of the word.
            context.globalCompositeOperation = "destination-out";
            context.beginPath();
            scene.ridge.split(" ").forEach((point, i) => {
                const [x, y] = point.split(",").map(Number);
                i ? context.lineTo(x, y) : context.moveTo(x, y);
            });
            context.closePath();
            context.fill();
            if (scene.sun) {
                const glare = context.createRadialGradient(scene.sun.x, scene.sun.y, 12, scene.sun.x, scene.sun.y, 105);
                glare.addColorStop(0, "white");
                glare.addColorStop(1, "transparent");
                context.fillStyle = glare;
                context.fillRect(scene.sun.x - 105, scene.sun.y - 105, 210, 210);
            }
            context.globalCompositeOperation = "source-over";
            if (scene.shore) {
                // Measured from the feet of the letters, where write() draws.
                const fade = context.createLinearGradient(0, 0, 0, -170);
                fade.addColorStop(0, "rgba(255, 255, 255, .14)");
                fade.addColorStop(1, "rgba(255, 255, 255, 0)");
                context.beginPath();
                context.rect(0, scene.shore, 1080, 170);
                context.clip();
                context.translate(0, 2 * scene.shore);
                context.scale(1, -1);
                context.fillStyle = fade;
                // Several faint copies blur the mirrored word, as ripples do.
                for (const ripple of [-6, -3, 0, 3, 6])
                    write(context, word, size, track, base + ripple);
            }
        }
        onWidthChanged: requestPaint()

        Connections {
            target: landscape
            function onSinkChanged() {
                letters.requestPaint();
            }
            function onWordChanged() {
                letters.requestPaint();
            }
        }
    }
}
