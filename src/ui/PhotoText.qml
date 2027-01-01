pragma ComponentBehavior: Bound

import QtQuick

// A value to read, select and copy. Characters that differ from the last photo's brighten.
TextEdit {
    id: root

    // What it says, in parts that may each have a CSS style and an alpha.
    property var parts: []
    // The same without styles.
    readonly property string words: parts.map(part => part.text).join("")
    // Screen readers say this first.
    property string label
    // In the small capitals of a label. Screen readers read it with its figure.
    property bool caption: false
    property bool moves: false
    // Where the letters of the first line stand.
    property real base: 0
    // From one line to the next. 0 takes the font's own.
    property int spacing: 0
    // True while the keyboard, not the pointer, holds the focus. Then all of the text is selected to show it.
    property bool marked: false
    property string last
    property list<int> fresh: [0, 0]
    property real light: 1
    readonly property string face: Qt.platform.os === "osx" ? "Avenir Next" : "Segoe UI"
    // Avenir Next has no Light and would draw Ultra Light.
    readonly property string thinFace: Qt.platform.os === "osx" ? "Avenir" : "Segoe UI"

    // Where the characters that differ start and end. Digits alone may differ inside a word;
    // otherwise only whole words stay.
    function changed(was: string, now: string): list<int> {
        const most = Math.min(was.length, now.length);
        let start = 0;
        let kept = 0;
        while (start < most && was[start] === now[start])
            start++;
        while (kept < most - start && was[was.length - 1 - kept] === now[now.length - 1 - kept])
            kept++;
        if (was.replace(/\d/g, "0") !== now.replace(/\d/g, "0")) {
            while (start && !" _\n".includes(now[start - 1]))
                start--;
            kept = 0;
        }
        return [start, now.length - kept];
    }

    function html(): string {
        const [start, end] = light < 1 ? fresh : [0, 0];
        let at = 0;
        let spans = "";
        for (const part of parts) {
            const cuts = [0, start - at, end - at, part.text.length].map(cut => Math.max(0, Math.min(part.text.length, cut)));
            for (let i = 0; i < 3; ++i) {
                const text = part.text.slice(cuts[i], cuts[i + 1]);
                if (!text)
                    continue;
                const color = Qt.rgba(1, 1, 1, (part.alpha ?? 1) * (i === 1 ? light : 1));
                spans += "<span style=\"color:" + color + ";" + (part.css ?? "") + "\">" + text.replace(/&/g, "&amp;").replace(/</g, "&lt;").replace(/>/g, "&gt;").replace(/\n/g, "<br/>") + "</span>";
            }
            at += part.text.length;
        }
        return "<p style=\"margin:0;white-space:pre-wrap;" + (spacing ? "-qt-line-height-type:fixed;line-height:" + spacing + "px" : "") + "\">" + spans + "</p>";
    }

    onWordsChanged: {
        brighten.stop();
        light = 1;
        fresh = changed(last, words);
        last = words;
        if (moves)
            brighten.start();
    }

    // In a line of its own height, Qt puts the letters at four fifths.
    y: Math.round(base) - (spacing ? .8 * spacing : baselineOffset)
    visible: words !== ""
    text: html()
    textFormat: TextEdit.RichText
    horizontalAlignment: TextEdit.AlignLeft
    readOnly: true
    selectByMouse: true
    activeFocusOnTab: !caption
    color: "white"
    selectionColor: "#59ffffff"
    font.family: face
    font.pixelSize: 10
    font.weight: Font.DemiBold
    font.letterSpacing: caption ? 1.5 : 0
    Accessible.ignored: caption
    Accessible.name: (label ? label + " " : "") + words.replace(/\n/g, " ")
    onFocusChanged: marked = focus && !press.active
    onActiveFocusChanged: {
        if (!activeFocus)
            deselect();
        else if (marked)
            selectAll();
    }
    // New text clears the selection.
    onTextChanged: {
        if (activeFocus && marked)
            selectAll();
    }
    Keys.onShortcutOverride: event => event.accepted = selectedText !== "" && event.matches(StandardKey.Copy)
    Keys.onPressed: event => {
        if (!selectedText || !event.matches(StandardKey.Copy))
            return;
        // Without the styles: white text would vanish on the page it is pasted into.
        plain.text = selectedText;
        plain.selectAll();
        plain.copy();
        event.accepted = true;
    }

    // Knows of a press before the text takes the focus for it.
    PointHandler {
        id: press
        onActiveChanged: {
            if (!active)
                return;
            root.marked = false;
            // Each step sets the text anew, which would forget where the selection starts.
            brighten.complete();
        }
    }
    TextEdit {
        id: plain
        visible: false
        textFormat: TextEdit.PlainText
    }
    NumberAnimation {
        id: brighten
        target: root
        property: "light"
        from: .4
        to: 1
        duration: 200
        easing.type: Easing.OutCubic
    }
}
