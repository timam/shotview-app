#!/usr/bin/env python3
"""Find possible line-art camera icons in a screenshot for human review."""

import argparse
import json
from pathlib import Path

import cv2
import numpy as np


def detect(image, region):
    x0, y0, width, height = region
    gray = cv2.cvtColor(image[y0:y0+height, x0:x0+width], cv2.COLOR_BGR2GRAY)
    mask = cv2.threshold(gray, 200, 255, cv2.THRESH_BINARY_INV)[1]
    count, _, stats, _ = cv2.connectedComponentsWithStats(mask)
    candidates = []
    for x, y, w, h, area in stats[1:count]:
        if (w < 36 or h < 26 or not 0.8 <= w / h <= 2.2 or area < (w + h)):
            continue
        # shortcut: tight screenshots may be rejected; use manual cropping for them.
        if w >= width * 0.9 and h >= height * 0.9:
            continue
        # shortcut: only dark-line cameras with a prominent round lens are detected;
        # upgrade this heuristic if a different icon style needs support.
        crop = mask[y:y+h, x:x+w]
        contours, _ = cv2.findContours(crop, cv2.RETR_LIST, cv2.CHAIN_APPROX_SIMPLE)
        lens = False
        for contour in contours:
            lx, ly, lw, lh = cv2.boundingRect(contour)
            perimeter = cv2.arcLength(contour, True)
            if not perimeter or lw < w * 0.23 or lh < h * 0.23:
                continue
            circularity = 4 * np.pi * abs(cv2.contourArea(contour)) / perimeter**2
            if (0.70 <= lw / lh <= 1.35 and circularity >= 0.45
                    and lx + lw / 2 >= w * 0.35):
                lens = True
                break
        if not lens:
            continue
        padding = max(2, round(min(w, h) * 0.025))
        left, top = max(0, x - padding), max(0, y - padding)
        right, bottom = min(width, x + w + padding), min(height, y + h + padding)
        candidates.append({
            "ink_box": [int(x0+x), int(y0+y), int(w), int(h)],
            "crop_box": [int(x0+left), int(y0+top), int(right-left), int(bottom-top)],
            "touches_region_edge": bool(x == 0 or y == 0 or x+w >= width or y+h >= height),
            "padding_clipped": bool(left == 0 or top == 0 or right == width or bottom == height),
        })
    # Circular lens components can also satisfy the body heuristic. Keep the
    # enclosing component so reviewers see the full candidate first.
    outer = []
    for candidate in candidates:
        x, y, w, h = candidate["ink_box"]
        if any(ox <= x and oy <= y and ox + ow >= x + w and oy + oh >= y + h
               and (ow > w or oh > h)
               for other in candidates for ox, oy, ow, oh in [other["ink_box"]]):
            continue
        outer.append(candidate)
    return sorted(outer, key=lambda c: (c["ink_box"][1], c["ink_box"][0]))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("screenshot", type=Path)
    parser.add_argument("output", type=Path, help="new directory for candidate crops and preview")
    parser.add_argument("--region", type=int, nargs=4, metavar=("X", "Y", "WIDTH", "HEIGHT"),
                        help="optional screenshot search region")
    args = parser.parse_args()
    if args.output.exists():
        parser.error("output directory already exists")
    image = cv2.imread(str(args.screenshot), cv2.IMREAD_UNCHANGED)
    if image is None or image.dtype != np.uint8 or image.ndim != 3 or image.shape[2] not in (3, 4):
        parser.error("expected a decodable 8-bit opaque color screenshot")
    if image.shape[2] == 4:
        if np.any(image[:, :, 3] != 255):
            parser.error("composite transparency before detection")
        image = cv2.cvtColor(image, cv2.COLOR_BGRA2BGR)
    h, w = image.shape[:2]
    region = args.region or [0, 0, w, h]
    x, y, rw, rh = region
    if x < 0 or y < 0 or rw <= 0 or rh <= 0 or x + rw > w or y + rh > h:
        parser.error("invalid search region")
    candidates = detect(image, region)
    args.output.mkdir(parents=True, exist_ok=False)
    preview = image.copy()
    for index, item in enumerate(candidates, 1):
        x, y, cw, ch = item["crop_box"]
        item["number"] = index
        item["crop_file"] = f"candidate-{index:02d}.png"
        if not cv2.imwrite(str(args.output / item["crop_file"]), image[y:y+ch, x:x+cw]):
            parser.exit(1, "could not write crop\n")
        cv2.rectangle(preview, (x, y), (x+cw-1, y+ch-1), (0, 0, 255), 2)
        cv2.putText(preview, str(index), (x, max(15, y-4)), cv2.FONT_HERSHEY_SIMPLEX,
                    0.7, (0, 0, 255), 2)
    if not cv2.imwrite(str(args.output / "candidates.png"), preview):
        parser.exit(1, "could not write candidate preview\n")
    (args.output / "candidates.json").write_text(json.dumps({
        "screenshot_size": [w, h], "search_region": region, "candidates": candidates,
        "note": "Candidates are heuristic, not model identification. Inspect each crop and verify the visible camera metadata."
    }, indent=2) + "\n")
    print(f"Found {len(candidates)} candidate(s). Review candidates.png and select the correct crop manually; "
          "verify model and padding. Edge-touching or clipped candidates are not reliable.")


if __name__ == "__main__":
    main()
