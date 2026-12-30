pragma ComponentBehavior: Bound

import QtQuick

// The opening screen's photo, with giant words standing behind its rocks. Each lesson of the tour has its own photo.
Item {
    id: landscape

    // The opening screen's, then one for each lesson.
    required property list<string> photos
    required property int lesson
    // The tour can start, so the next photo loads too.
    required property bool ahead
    required property string typeface
    // Two rows and the size of their letters.
    required property list<string> words
    required property list<real> sizes
    // The words stand in the sky, clear of the rocks, instead of behind them.
    required property bool high
    // The second row's baseline. High rows of every size have their tops level.
    readonly property real secondLine: high ? 190 + .67 * sizes[1] : 468
    // The words start this far below their place, and rise to it.
    required property real sink
    required property bool animate
    required property bool wordless
    // A photo is dragged over it.
    required property bool dropping
    readonly property bool ready: pictures.count > 0 && (pictures.itemAt(0) as Image)?.status === Image.Ready

    // The outline of the rocks and the person on them, in pixels on a 1080 x 720 photo, as is all of the drawing below.
    // It is traced by hand for the first photo. The words of a lesson stand in front of its photo.
    readonly property string ridge: "0,545 8,538 40,541 90,543 130,546 205,550 206.5,517 207,480 210,464 214,446 219,439 228,428 235,422 " + "240,418 244.5,416.5 249,417.5 252,422.5 256,433 259,444 262,457 266,469 268,476 270.5,487 275,490 285,500 " + "300,512 318,520 335,538 360,543 380,546 410,542 430,536 445,530 470,522 480,510 485,501 491,492.5 498,484 " + "505,472.5 511,464 517.5,458 524,454.5 529,453.5 534,455.5 538,458 540,462 540.5,468 544,476 547.5,480.5 " + "550.5,489.5 554.5,499.5 557,510 562,515 575,522 590,540 604,568 640,545 648,540 655,520 672,505 690,496 " + "714,491 718.5,490.5 717.5,477.5 715.5,476.5 716.5,468 715.5,462 716.5,458 718.5,457.5 720.5,459 722,463.5 " + "725.5,465.5 727,470 726.5,475.5 723,477.5 722,490.5 745,491 770,497 800,512 830,530 850,545 862,572 " + "880,575 905,582 906,540 906,500 912,485 925,474 945,466 958,464 968,470 978,480 984,500 988,530 986,550 " + "1000,560 1010,570 1035,562 1060,566 1080,575 1080,720 0,720"

    Behavior on sink {
        enabled: landscape.animate
        NumberAnimation {
            duration: 600
            easing.type: Easing.OutQuint
        }
    }

    // New words come from this far below their place.
    property real rise: 0
    onWordsChanged: {
        if (ready && animate)
            rising.restart();
    }
    NumberAnimation {
        id: rising
        target: landscape
        property: "rise"
        from: 190
        to: 0
        duration: 600
        easing.type: Easing.OutQuint
    }

    // A later photo lies on the earlier ones: NEXT fades it in, a step back fades it out.
    Repeater {
        id: pictures
        model: landscape.photos
        Image {
            id: picture
            required property string modelData
            required property int index
            objectName: "scenePhoto"
            anchors.fill: parent
            opacity: index <= landscape.lesson ? 1 : 0
            // Well covered by later ones, it isn't drawn.
            visible: opacity > 0 && index >= landscape.lesson - 2
            source: index <= landscape.lesson + (landscape.ahead ? 1 : 0) || opacity > 0 ? modelData : ""
            // Enough for the whole screen, so that it isn't read again while it grows.
            sourceSize.width: Math.min(index ? 1600 : 2000, Math.ceil(Screen.width * Screen.devicePixelRatio))
            fillMode: Image.PreserveAspectCrop
            asynchronous: true
            Behavior on opacity {
                enabled: landscape.animate
                NumberAnimation {
                    duration: 400
                }
            }
            // A darker sky behind the words.
            Rectangle {
                anchors.fill: parent
                visible: picture.status === Image.Ready
                gradient: Gradient {
                    GradientStop {
                        position: 0
                        color: picture.index ? "#70080e1e" : "#800e1c34"
                    }
                    GradientStop {
                        position: picture.index ? .45 : .6
                        color: picture.index ? "#57080e1e" : "#330e1c34"
                    }
                    GradientStop {
                        position: picture.index ? .72 : .8
                        color: picture.index ? "#00080e1e" : "#000c121c"
                    }
                }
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
            const advance = i => context.measureText(text.slice(i, i + 2)).width - context.measureText(text.slice(i + 1, i + 2)).width + 5;
            let wide = -5;
            for (let i = 0; i < text.length; ++i)
                wide += advance(i);
            const fit = Math.min(1, 1040 / wide);
            context.save();
            context.translate(540 - wide * fit / 2, baseline + landscape.sink + landscape.rise);
            context.scale(fit, fit);
            for (let i = 0, x = 0; i < text.length; x += advance(i++))
                context.fillText(text[i], x, 0);
            context.restore();
        }

        // The photo loses as much at the top as at the bottom when it fills a wider screen.
        y: (parent.height - parent.width / 1.5) / 2
        width: parent.width
        height: width / 1.5 * .82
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
            context.globalAlpha = 1 - landscape.rise / 190;
            if (landscape.dropping) {
                write(context, qsTr("DROP"), 316, 440);
            } else {
                write(context, landscape.words[0], landscape.sizes[0], landscape.high ? 152 : 295);
                write(context, landscape.words[1], landscape.sizes[1], landscape.secondLine);
            }

            // The rocks stand in front of the words.
            if (landscape.high)
                return;
            context.globalAlpha = 1;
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
            function onRiseChanged() {
                letters.requestPaint();
            }
            function onWordsChanged() {
                letters.requestPaint();
            }
            function onSizesChanged() {
                letters.requestPaint();
            }
            function onHighChanged() {
                letters.requestPaint();
            }
            function onDroppingChanged() {
                letters.requestPaint();
            }
        }
    }
}
