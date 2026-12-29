.pragma library

// The rectangle on the way between two others, from 0 at the first to 1 at the second.
function between(from, to, part) {
    const at = (a, b) => a + (b - a) * part;
    return Qt.rect(at(from.x, to.x), at(from.y, to.y), at(from.width, to.width), at(from.height, to.height));
}
