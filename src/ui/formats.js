.pragma library

// Photo formats in the order Preferences lists them, under their camera maker or full name.
const kinds = [
    ["", "JPEG HEIC PNG TIFF WEBP GIF AVIF HEIF APNG JFIF"], ["JPEG XL", "JXL"], ["JPEG 2000", "JP2"],
    ["PHOTOSHOP", "PSD"], ["", "BMP EXR"], ["RADIANCE", "PIC"],
    ["CANON", "CR3 CR2 CRW"], ["NIKON", "NEF NRW"], ["SONY", "ARW SR2 SRF"], ["FUJIFILM", "RAF"],
    ["PANASONIC", "RW2 RAW"], ["OLYMPUS", "ORF"], ["LEICA", "RWL"], ["PENTAX", "PEF"],
    ["HASSELBLAD", "3FR FFF"], ["PHASE ONE", "IIQ"], ["SAMSUNG", "SRW"], ["SIGMA", "X3F"],
    ["SINAR", "STI"], ["GOPRO", "GPR"], ["KODAK", "DCR KDC"], ["MINOLTA", "MRW MDC"],
    ["LEAF", "MOS"], ["EPSON", "ERF"], ["ADOBE", "DNG"]
];
const makers = new Map();
for (const [maker, names] of kinds)
    names.split(" ").forEach(name => makers.set(name, maker));

function maker(name) {
    return makers.get(name) ?? "";
}

// Finds a format by its file ending or its maker. Radiance photos also end in .hdr.
function find(text, available) {
    const known = [...makers.keys()].filter(name => available.includes(name));
    return known.concat(available.filter(name => !makers.has(name))).filter(name => name.startsWith(text)
        || maker(name).startsWith(text) || (name === "PIC" && text.length > 1 && "HDR".startsWith(text)));
}
