#!/usr/bin/env python3
"""Score a rendered drawing's outline against a camera photo on a plain light background.

The marks can reject a wrong outline. They do not judge the parts inside it, so a pass is not acceptance.
"""

import argparse
import json
from pathlib import Path

import cv2
import numpy as np

MARKS = {"whole_min": 96.0, "top_third_min": 94.0, "edge_p95_max": 1.25}


def silhouette(ink):
    """Everything the outside background cannot reach, largest piece only."""
    grown = cv2.copyMakeBorder(ink, 2, 2, 2, 2, cv2.BORDER_CONSTANT, value=0)
    cv2.floodFill(grown, np.zeros((grown.shape[0] + 2, grown.shape[1] + 2), np.uint8), (0, 0), 128)
    solid = (grown != 128)[2:-2, 2:-2].astype(np.uint8)
    count, labels, stats, _ = cv2.connectedComponentsWithStats(solid)
    if count < 2:
        raise ValueError("no camera outline found; check the background and that the outline is closed")
    return (labels == 1 + np.argmax(stats[1:, cv2.CC_STAT_AREA])).astype(np.uint8)


def overlap(a, b):
    return float((a & b).sum() / max(1, (a | b).sum()) * 100)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("photo", type=Path)
    parser.add_argument("draft", type=Path, help="render with dark lines on a light background")
    parser.add_argument("--place", nargs=3, type=float, required=True, metavar=("SCALE", "X", "Y"),
                        help="render pixel = SCALE * photo pixel + (X, Y)")
    parser.add_argument("--stroke", type=int, default=16, help="main line width in render pixels")
    parser.add_argument("--light", type=int, default=200, help="photo background is at or above this")
    args = parser.parse_args()
    photo = cv2.imread(str(args.photo), cv2.IMREAD_COLOR)
    draft = cv2.imread(str(args.draft), cv2.IMREAD_GRAYSCALE)
    if photo is None or draft is None:
        parser.error("cannot read photo or draft")
    if args.place[0] <= 0 or args.stroke < 1:
        parser.error("scale and stroke must be positive")
    height, width = draft.shape
    scale, x, y = args.place
    darkest = cv2.warpAffine(photo, np.float32([[scale, 0, x], [0, scale, y]]), (width, height),
                             borderValue=(255, 255, 255), flags=cv2.INTER_CUBIC).min(axis=2)
    try:
        ink = cv2.morphologyEx((darkest < args.light).astype(np.uint8) * 255, cv2.MORPH_CLOSE, np.ones((5, 5)))
        real = silhouette(ink)
        # Lines are centred on the edge, so take half a line off the drawing.
        size = args.stroke // 2 * 2 - 1
        drawn = cv2.erode(silhouette((draft < 128).astype(np.uint8) * 255),
                          cv2.getStructuringElement(cv2.MORPH_ELLIPSE, (size, size)))
    except ValueError as error:
        parser.error(str(error))
    left, top, w, h = cv2.boundingRect(real)
    third = slice(top, top + int(h * .3))
    edges = [cv2.morphologyEx(m, cv2.MORPH_GRADIENT, np.ones((3, 3), np.uint8)) > 0 for m in (real, drawn)]
    away = [cv2.distanceTransform((~e).astype(np.uint8), cv2.DIST_L2, 5) for e in edges]
    gaps = np.concatenate([away[0][edges[1]], away[1][edges[0]]]) / w * 100
    result = {"whole": round(overlap(real, drawn), 2),
              "top_third": round(overlap(real[third], drawn[third]), 2),
              "edge_p95": round(float(np.percentile(gaps, 95)), 2)}
    result["outline_passes"] = (result["whole"] >= MARKS["whole_min"]
                                and result["top_third"] >= MARKS["top_third_min"]
                                and result["edge_p95"] <= MARKS["edge_p95_max"])
    print(json.dumps({**result, "marks": MARKS}, indent=2))


if __name__ == "__main__":
    main()
