pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Shapes

// A word in outline that fills with light from the left. Its top is the top of the capitals.
Item {
    id: word

    required property string text
    required property font face
    required property real size
    // From 0, hollow, to 1.
    required property real fill
    property bool lit: false
    // From one line of the word to the next.
    property real lineHeight: size * .9

    // The outline is half outside the letters.
    readonly property int bleed: 4

    FontMetrics {
        id: ruler
        font: word.face
    }

    component Outline: Shape {
        id: outline
        required property string line
        property color inside: "transparent"
        // PathText starts at the top of the ink, which a round letter pushes above the capitals.
        readonly property real overshoot: ruler.tightBoundingRect(line).y - ruler.tightBoundingRect("H").y
        readonly property real scaling: word.size / ruler.font.pixelSize
        preferredRendererType: Shape.CurveRenderer
        antialiasing: true
        ShapePath {
            strokeColor: "white"
            strokeWidth: Math.max(1.5, Math.min(2, word.size * .013))
            joinStyle: ShapePath.MiterJoin
            fillColor: outline.inside
            fillRule: ShapePath.WindingFill
            PathText {
                y: outline.overshoot * outline.scaling
                text: outline.line
                font.family: word.face.family
                font.weight: word.face.weight
                font.pixelSize: word.size
            }
        }
    }

    Repeater {
        model: word.text.split("\n")
        delegate: Item {
            id: row
            required property int index
            required property string modelData
            y: index * word.lineHeight
            width: ruler.advanceWidth(modelData) * word.size / ruler.font.pixelSize
            height: word.size
            Outline {
                visible: word.fill < 1
                line: row.modelData
                inside: word.lit ? "#33ffffff" : "transparent"
            }
            Item {
                x: -word.bleed
                y: -word.bleed
                visible: word.fill > 0
                width: word.bleed + word.fill * row.width + (word.fill < 1 ? 0 : word.bleed)
                height: row.height
                clip: word.fill < 1
                Outline {
                    x: word.bleed
                    y: word.bleed
                    line: row.modelData
                    inside: "white"
                }
            }
        }
    }
}
