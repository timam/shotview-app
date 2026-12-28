import QtQuick

// The opening screen's photo, with giant words standing behind its mountains.
Item {
    id: landscape

    required property string photo
    required property string typeface
    // The words start this far below their place, and rise to it.
    required property real sink
    required property bool animate
    required property bool wordless
    // A photo is dragged over it.
    required property bool dropping
    readonly property bool ready: picture.status === Image.Ready

    // The outline of the mountains, in pixels on a 1080 x 720 photo, as is all of the drawing below.
    // It is traced by hand, so a new photo needs a new one.
    readonly property string ridge: "0,254 6,254 18,269 21,274 24,276 27,271 30,269 33,274 36,267 45,265 48,260 51,259 57,284 " + "60,285 63,278 66,280 69,270 72,275 78,270 81,257 87,254 96,247 99,237 105,236 108,240 " + "117,258 126,270 129,248 132,270 135,276 138,274 141,265 153,279 156,290 159,290 171,275 " + "174,275 177,267 180,264 183,255 186,251 201,240 210,237 234,223 240,214 255,201 258,203 " + "264,211 279,223 285,226 288,233 291,232 294,238 297,234 300,235 306,237 309,244 312,240 " + "330,247 333,250 339,250 342,253 345,263 348,261 351,257 354,260 357,281 360,281 366,287 " + "369,281 372,283 378,274 381,276 384,286 387,282 393,285 396,292 399,289 402,289 408,295 " + "414,288 417,296 426,302 429,302 432,305 438,297 447,296 450,283 453,285 462,280 468,279 " + "471,285 480,276 489,270 501,270 507,274 510,279 519,285 528,287 534,292 540,294 549,300 " + "555,301 561,305 573,307 576,310 579,311 588,319 591,320 600,316 621,319 624,322 627,320 " + "630,323 636,325 654,324 657,327 666,324 672,320 681,323 684,331 690,333 705,330 720,330 " + "723,316 726,315 741,317 753,322 771,321 777,319 783,322 789,319 795,324 804,324 831,316 " + "837,318 843,315 861,303 864,304 876,313 885,311 894,318 897,319 903,319 909,315 912,316 " + "918,312 924,313 927,312 930,314 942,308 948,308 957,311 963,311 966,320 969,320 975,318 " + "993,307 1017,294 1020,296 1026,295 1032,297 1038,294 1062,292 1080,285 1080,720 0,720"

    Behavior on sink {
        enabled: landscape.animate
        NumberAnimation {
            duration: 550
            easing.type: Easing.OutQuint
        }
    }

    Image {
        id: picture
        anchors.fill: parent
        source: landscape.photo
        // Enough for the whole screen, so that it isn't read again while it grows.
        sourceSize.width: Math.min(2000, Math.ceil(Screen.width * Screen.devicePixelRatio))
        fillMode: Image.PreserveAspectCrop
        asynchronous: true
    }
    // A darker sky behind the words.
    Rectangle {
        anchors.fill: parent
        gradient: Gradient {
            GradientStop {
                position: 0
                color: "#80181a3a"
            }
            GradientStop {
                position: .45
                color: "#38181a3a"
            }
            GradientStop {
                position: .62
                color: "transparent"
            }
        }
    }

    Canvas {
        id: letters
        objectName: "giantWords"
        // Hidden words aren't painted while the landscape grows, but once more as they return.
        readonly property bool shown: opacity > 0
        onShownChanged: requestPaint()

        // Letters stand a little apart, as in the rest of ShotView's capitals.
        function write(context: var, text: string, size: real, baseline: real) {
            context.font = "bold " + size + "px '" + landscape.typeface + "'";
            const advance = i => context.measureText(text.slice(i, i + 2)).width - context.measureText(text.slice(i + 1, i + 2)).width + 4;
            let wide = -4;
            for (let i = 0; i < text.length; ++i)
                wide += advance(i);
            const fit = Math.min(1, 1040 / wide);
            context.save();
            context.translate(540 - wide * fit / 2, baseline + landscape.sink);
            context.scale(fit, fit);
            for (let i = 0, x = 0; i < text.length; x += advance(i++))
                context.fillText(text[i], x, 0);
            context.restore();
        }

        // The photo loses as much at the top as at the bottom when it fills a wider screen.
        y: (parent.height - parent.width / 1.5) / 2
        width: parent.width
        height: width / 1.5 * .8
        opacity: landscape.wordless ? 0 : 1
        Behavior on opacity {
            enabled: landscape.animate
            NumberAnimation {
                duration: 250
            }
        }
        onPaint: {
            if (!shown)
                return;
            const context = getContext("2d");
            context.reset();
            context.scale(landscape.width / 1080, landscape.width / 1080);
            context.fillStyle = "white";
            if (landscape.dropping) {
                write(context, qsTr("DROP"), 316, 318);
            } else {
                write(context, "OPEN A", 152, 126);
                write(context, "PHOTO", 206, 284);
            }

            // The mountains stand in front of the words.
            context.globalCompositeOperation = "destination-out";
            context.beginPath();
            landscape.ridge.split(" ").forEach((point, i) => {
                const [x, y] = point.split(",").map(Number);
                i ? context.lineTo(x, y) : context.moveTo(x, y);
            });
            context.closePath();
            context.fill();
        }
        onWidthChanged: requestPaint()

        Connections {
            target: landscape
            function onSinkChanged() {
                letters.requestPaint();
            }
            function onDroppingChanged() {
                letters.requestPaint();
            }
        }
    }
}
