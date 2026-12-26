#!/usr/bin/env python3
"""Produce measurement guides for one exact camera database record."""

import argparse
import json
from pathlib import Path

import cv2
import numpy as np


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("brand")
    parser.add_argument("model")
    parser.add_argument("output", type=Path, help="new directory for the analysis")
    parser.add_argument("--database", type=Path, default=Path("assets/cameras/database/camera-data.json"))
    parser.add_argument("--clone", type=Path, default=Path("assets/cameras/database/CameraDatabase"))
    args = parser.parse_args()

    records = json.loads(args.database.read_text())
    matches = [(i, item) for i, item in enumerate(records)
               if item.get("Brand", "").casefold() == args.brand.casefold()
               and item.get("Model", "").casefold() == args.model.casefold()]
    if len(matches) != 1:
        parser.error(f"expected one exact brand/model record, found {len(matches)}")
    index, record = matches[0]
    root = args.clone.resolve()
    image_path = (root / record["image_file"]).resolve()
    if not image_path.is_relative_to(root) or not image_path.is_file():
        parser.error("record image is missing or outside the clone")
    image = cv2.imread(str(image_path), cv2.IMREAD_COLOR)
    if image is None:
        parser.error("cannot decode record image")

    gray = cv2.cvtColor(image, cv2.COLOR_BGR2GRAY)
    edges = cv2.Canny(gray, 60, 150)
    height, width = gray.shape
    # shortcut: Hough circles are candidates only; inspect them for each image.
    circles = cv2.HoughCircles(gray, cv2.HOUGH_GRADIENT, 1.2, min(height, width) / 6,
                               param1=100, param2=25, minRadius=3,
                               maxRadius=min(height, width) // 2)
    candidates = [] if circles is None else np.round(circles[0], 2).tolist()
    guide = image.copy()
    for x, y, radius in candidates:
        cv2.circle(guide, (round(x), round(y)), round(radius), (0, 0, 255), 1)
    args.output.mkdir(parents=True, exist_ok=False)
    cv2.imwrite(str(args.output / "edges.png"), edges)
    cv2.imwrite(str(args.output / "circles.png"), guide)
    (args.output / "measurements.json").write_text(json.dumps({
        "brand": record["Brand"], "model": record["Model"], "record_index": index,
        "image_file": record["image_file"], "image_path": str(image_path),
        "image_size_px": [width, height], "circle_candidates_xy_radius_px": candidates,
    }, indent=2) + "\n")
    print(f"Analysis saved to {args.output}; circle candidates require visual review.")


if __name__ == "__main__":
    main()
