#!/usr/bin/env python3
"""Crop a screenshot and uniformly fit it to an opaque comparison canvas."""

import argparse
from pathlib import Path

import cv2
import numpy as np


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("image", type=Path)
    parser.add_argument("output", type=Path)
    parser.add_argument("--crop", type=int, nargs=4, metavar=("X", "Y", "WIDTH", "HEIGHT"), required=True)
    parser.add_argument("--size", type=int, nargs=2, metavar=("WIDTH", "HEIGHT"), required=True)
    parser.add_argument("--background", type=int, default=245, help="gray background, 0–255")
    args = parser.parse_args()
    if args.output.exists():
        parser.error("output already exists")
    image = cv2.imread(str(args.image), cv2.IMREAD_UNCHANGED)
    if image is None or image.dtype != np.uint8 or image.ndim != 3 or image.shape[2] not in (3, 4):
        parser.error("expected a decodable 8-bit opaque color image")
    if image.shape[2] == 4:
        if np.any(image[:, :, 3] != 255):
            parser.error("composite transparent input before cropping")
        image = cv2.cvtColor(image, cv2.COLOR_BGRA2BGR)
    x, y, w, h = args.crop
    width, height = args.size
    if (x < 0 or y < 0 or w <= 0 or h <= 0 or x + w > image.shape[1]
            or y + h > image.shape[0] or width <= 0 or height <= 0
            or not 0 <= args.background <= 255):
        parser.error("invalid crop, canvas size, or background")
    scale = min(width / w, height / h)
    sw, sh = max(1, round(w * scale)), max(1, round(h * scale))
    resized = cv2.resize(image[y:y+h, x:x+w], (sw, sh), interpolation=cv2.INTER_AREA)
    canvas = np.full((height, width, 3), args.background, dtype=np.uint8)
    left, top = (width - sw) // 2, (height - sh) // 2
    canvas[top:top+sh, left:left+sw] = resized
    if not cv2.imwrite(str(args.output), canvas):
        parser.exit(1, "could not write output image\n")


if __name__ == "__main__":
    main()
