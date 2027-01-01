pragma ComponentBehavior: Bound

import QtQuick

// A row of figures under small labels. A missing one leaves no gap.
Item {
    id: row

    // Which figures, in order, and for each of them its label and text, or nothing.
    required property list<string> names
    required property var values
    required property bool moves
    required property int size
    required property int smallSize
    property bool thin: false
    property real smallAlpha: .78
    property real letterSpacing: -.2
    // The distance between two figures, as long as they fit.
    required property real column
    // Where the labels' and the figures' letters stand.
    required property real labelBase
    required property real figureBase
    readonly property var present: names.filter(name => values[name])
    // Where each figure stands, and how much smaller all of them must be to fit.
    readonly property var places: {
        for (let scale = 1; ; scale -= .05) {
            const starts = [];
            let end = 0;
            for (const name of present) {
                const start = Math.max(starts.length * column, starts.length ? end + 12 : 0);
                const [before, first, between, second, after] = split(values[name].text);
                const natural = large.advanceWidth(first + second) + small.advanceWidth(before + between + after);
                end = start + Math.max(labels.advanceWidth(values[name].label), natural * scale);
                starts.push(start);
            }
            if (end <= width || scale < .5)
                return {
                    scale,
                    starts
                };
        }
    }

    // Small and large in turn: 1/320 is "1/" and "320", 42.6 MB is "42.6" and " MB".
    function split(text: string): list<string> {
        // A date is no number with a unit.
        const found = /\d{4}$/.test(text) && text.includes(" ") && !text.includes("×") ? null : /^(1\/|ƒ\/|f\/|F)?([\d.,:]+)( × )?([\d.,]+)?(.*)$/.exec(text.replace(/^(1\/\d+) s$/, "$1"));
        return found ? [(found[1] ?? "").replace(/ƒ\/|F/, "f/"), found[2], found[3] ?? "", found[4] ?? "", found[5]] : ["", text, "", "", ""];
    }

    FontMetrics {
        id: large
        font.family: row.thin ? model.thinFace : model.face
        font.pixelSize: row.size
        font.weight: row.thin ? Font.Light : Font.Normal
        font.letterSpacing: row.letterSpacing
    }
    FontMetrics {
        id: small
        font.family: large.font.family
        font.pixelSize: row.smallSize
        font.weight: large.font.weight
    }
    FontMetrics {
        id: labels
        font: model.font
    }
    PhotoText {
        id: model
        caption: true
        visible: false
    }

    Repeater {
        model: row.names
        Item {
            id: figure
            required property string modelData
            readonly property var value: row.values[modelData] ?? null
            readonly property int at: row.present.indexOf(modelData)
            objectName: "info" + modelData
            visible: value !== null
            x: row.places.starts[at] ?? 0
            width: childrenRect.width
            height: row.height
            PhotoText {
                id: title
                caption: true
                objectName: "label"
                base: row.labelBase
                moves: row.moves
                parts: [
                    {
                        text: figure.value?.label ?? "",
                        alpha: .78
                    }
                ]
            }
            PhotoText {
                objectName: "figure"
                base: row.figureBase
                moves: row.moves
                label: title.words
                font.family: large.font.family
                font.weight: large.font.weight
                font.pixelSize: Math.floor(row.size * row.places.scale)
                font.letterSpacing: row.letterSpacing
                parts: row.split(figure.value?.text ?? "").map((text, i) => i % 2 ? {
                        text
                    } : {
                        text,
                        alpha: row.smallAlpha,
                        css: "letter-spacing:0px;font-size:" + Math.floor(row.smallSize * row.places.scale) + "px"
                    })
            }
        }
    }
}
