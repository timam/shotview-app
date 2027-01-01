#!/usr/bin/env python3
"""Save brightened close-ups of a photo with a labelled pixel grid, optionally with a draft drawn on top."""

import argparse
from pathlib import Path

import cv2
import numpy as np


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("photo", type=Path)
    parser.add_argument("output", type=Path, help="new directory for the close-ups")
    parser.add_argument("--region", nargs=5, action="append", required=True,
                        metavar=("NAME", "X", "Y", "W", "H"), help="photo pixels; repeat per region")
    parser.add_argument("--zoom", type=int, default=4)
    parser.add_argument("--grid", type=int, default=20, help="grid spacing in photo pixels")
    parser.add_argument("--gamma", type=float, default=2.2, help="above 1 brightens dark areas")
    parser.add_argument("--draft", type=Path, help="rendered draft with dark lines on a light background")
    parser.add_argument("--place", nargs=3, type=float, metavar=("SCALE", "X", "Y"),
                        help="render pixel = SCALE * photo pixel + (X, Y)")
    args = parser.parse_args()
    if (args.draft is None) != (args.place is None):
        parser.error("--draft and --place go together")
    if min(args.zoom, args.grid, args.gamma) <= 0 or (args.place and args.place[0] <= 0):
        parser.error("zoom, grid, gamma and scale must be positive")

    photo = cv2.imread(str(args.photo), cv2.IMREAD_COLOR)
    if photo is None:
        parser.error("cannot read photo")
    draft = None
    if args.draft:
        draft = cv2.imread(str(args.draft), cv2.IMREAD_GRAYSCALE)
        if draft is None:
            parser.error("cannot read draft")
    height, width = photo.shape[:2]
    regions = []
    for name, *numbers in args.region:
        try:
            x, y, w, h = map(int, numbers)
        except ValueError:
            parser.error(f"region {name}: X Y W H must be whole numbers")
        if Path(name).name != name or name in {r[0] for r in regions}:
            parser.error(f"region {name!r}: use a unique plain name")
        if x < 0 or y < 0 or w <= 0 or h <= 0 or x + w > width or y + h > height:
            parser.error(f"region {name} is outside the {width} x {height} photo")
        regions.append((name, x, y, w, h))

    bright = (255 * (photo / 255.0) ** (1 / args.gamma)).astype(np.uint8)
    args.output.mkdir(parents=True, exist_ok=False)
    z = args.zoom
    for name, x, y, w, h in regions:
        view = cv2.resize(bright[y:y + h, x:x + w], None, fx=z, fy=z, interpolation=cv2.INTER_CUBIC)
        for gx in range(-(-x // args.grid) * args.grid, x + w, args.grid):
            cv2.line(view, ((gx - x) * z, 0), ((gx - x) * z, h * z), (90, 90, 255), 1)
            cv2.putText(view, str(gx), ((gx - x) * z + 2, 12), cv2.FONT_HERSHEY_SIMPLEX, .42, (0, 0, 255), 1)
        for gy in range(-(-y // args.grid) * args.grid, y + h, args.grid):
            cv2.line(view, (0, (gy - y) * z), (w * z, (gy - y) * z), (90, 90, 255), 1)
            cv2.putText(view, str(gy), (2, (gy - y) * z - 2), cv2.FONT_HERSHEY_SIMPLEX, .42, (0, 0, 255), 1)
        if draft is not None:
            scale, tx, ty = args.place
            matrix = np.float32([[scale / z, 0, scale * x + tx], [0, scale / z, scale * y + ty]])
            lines = cv2.warpAffine(draft, matrix, (w * z, h * z), borderValue=255,
                                   flags=cv2.INTER_LINEAR | cv2.WARP_INVERSE_MAP)
            view[lines < 128] = (255, 200, 0)
        cv2.imwrite(str(args.output / f"{name}.png"), view)
    print(f"{len(regions)} close-ups saved to {args.output}; read edge positions from the grid.")


if __name__ == "__main__":
    main()
