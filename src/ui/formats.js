.pragma library

// Photo formats in the order Preferences lists them: the most common, the everyday, and the cameras'.
const common = ["JPEG", "HEIC", "PNG", "TIFF"];
const everyday = ["WEBP", "GIF", "AVIF", "HEIF", "APNG", "JFIF", "JXL", "JP2", "BMP", "EXR", "PIC"];
const cameras = [
    ["CANON", "CR3 CR2 CRW"], ["NIKON", "NEF NRW"], ["SONY", "ARW SR2 SRF"], ["ADOBE", "DNG"], ["FUJIFILM", "RAF"],
    ["PANASONIC", "RW2 RAW"], ["OLYMPUS", "ORF"], ["LEICA", "RWL"], ["PENTAX", "PEF"], ["HASSELBLAD", "3FR FFF"],
    ["PHASE ONE", "IIQ"], ["SAMSUNG", "SRW"], ["SIGMA", "X3F"], ["SINAR", "STI"], ["GOPRO", "GPR"],
    ["KODAK", "DCR KDC"], ["MINOLTA", "MRW MDC"], ["LEAF", "MOS"], ["EPSON", "ERF"]
];
// The camera maker, or the full name of a short one.
const makers = new Map([["JXL", "JPEG XL"], ["JP2", "JPEG 2000"], ["PIC", "RADIANCE"]]);
for (const [maker, names] of cameras)
    names.split(" ").forEach(name => makers.set(name, maker));

function maker(name) {
    return makers.get(name) ?? "";
}

// The offer to make ShotView the default, also in the tour.
function question(name) {
    return qsTr("ALWAYS OPEN %1 IN SHOTVIEW?").arg(name);
}

// Finds a format by its file ending or its maker. Radiance photos also end in .hdr.
// Spaces are left out, because the space bar also chooses.
function matches(name, text) {
    return name.startsWith(text) || maker(name).replace(" ", "").startsWith(text) || (name === "PIC" && text.length > 1 && "HDR".startsWith(text));
}

// Splits cells into rows that are about equally full.
function split(widths, count) {
    const sums = [0];
    widths.forEach(width => sums.push(sums[sums.length - 1] + width));
    // The best way to end each row, by row and by the cells used so far.
    let best = sums.map((sum, used) => ({ cost: used ? Infinity : 0, worst: 0, ends: [] }));
    for (let row = 0; row < count; ++row) {
        best = sums.map((sum, used) => {
            let found = { cost: Infinity, worst: 0, ends: [] };
            for (let from = 0; from < used; ++from) {
                const width = sum - sums[from];
                const cost = best[from].cost + width * width;
                if (cost < found.cost)
                    found = { cost, worst: Math.max(best[from].worst, width), ends: [...best[from].ends, used] };
            }
            return found;
        });
    }
    return best[widths.length];
}

// Gives every format a cell, in rows that fill width and height, with words as large as they fit.
// ems(text) is the width of a word at size 1. The formats of one maker stay side by side.
function arrange(available, width, height, ems) {
    const known = names => names.filter(name => available.includes(name)).map(name => [name]);
    const raw = cameras.map(([, names]) => names.split(" ").filter(name => available.includes(name))).filter(names => names.length);
    const others = available.filter(name => !common.includes(name) && !everyday.includes(name) && !raw.some(names => names.includes(name)));
    // How tall a row is for its words, and how much smaller those are than the ones above.
    const sets = [
        { units: known(common), most: 2, tall: 1.62, step: 1 },
        { units: [...known(everyday), ...others.map(name => [name])], most: 6, tall: 1.62, step: .66 },
        { units: raw, most: 9, tall: 1.82, step: .8 }
    ].filter(set => set.units.length);
    for (const set of sets) {
        const widths = set.units.map(names => names.reduce((sum, name) => sum + ems(name) + .62, 0));
        set.ways = Array.from({ length: Math.min(set.most, widths.length) }, (_, i) => split(widths, i + 1));
    }

    let best = { score: -1 };
    const compare = ways => {
        let above = 160;
        const sizes = ways.map((way, i) => above = Math.min(above * (i ? sets[i].step : 1), width / way.worst));
        const rows = ways.reduce((sum, way, i) => sum + way.ends.length * sizes[i] * sets[i].tall, 0);
        const fit = Math.min(1, height / rows);
        // Small words gain the most from being larger.
        const score = sizes.reduce((sum, size, i) => sum + size * fit * [.6, 1, 2][i], 0);
        if (score > best.score)
            best = { score, ways, sizes: sizes.map(size => size * fit), scale: height / (rows * fit) };
    };
    const choose = (i, ways) => i === sets.length ? compare(ways) : sets[i].ways.forEach(way => choose(i + 1, [...ways, way]));
    if (!sets.length)
        return [];
    choose(0, []);

    const cells = [];
    let top = 0;
    let row = 0;
    sets.forEach(({ units, tall }, i) => {
        const size = best.sizes[i];
        let from = 0;
        for (const end of best.ways[i].ends) {
            const line = [].concat(...units.slice(from, end).map(names => names.map((name, k) => ({ name, joined: k > 0 }))));
            const spare = (width - line.reduce((sum, cell) => sum + ems(cell.name) * size, 0)) / line.length;
            const bottom = top + size * tall * best.scale;
            let left = 0;
            for (const cell of line) {
                const right = left + ems(cell.name) * size + spare;
                cells.push(Object.assign(cell, {
                    size, row, camera: units === raw,
                    x: Math.round(left), y: Math.round(top),
                    width: Math.round(right) - Math.round(left), height: Math.round(bottom) - Math.round(top)
                }));
                left = right;
            }
            top = bottom;
            from = end;
            ++row;
        }
    });
    return cells;
}
