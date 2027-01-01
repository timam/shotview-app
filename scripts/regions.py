#!/usr/bin/env python3
"""Writes assets/map/regions.bin, which src/map/regions.cpp reads.

    python3 scripts/regions.py ne_10m_admin_1_states_provinces.geojson \\
        ne_10m_geography_marine_polys.geojson assets/map/regions.bin

The sources are Natural Earth's 1:10m states and provinces and its marine areas, both public domain.
"""
import json
import math
import struct
import sys
from array import array

STEP = 0.02
ROWS, COLUMNS = 9000, 18000
COAST = 3  # cells, 0.06 degrees: this close to land, a place is on land, and at its sea too.


def land_name(p):
    region = p.get("name_en") or p.get("name")
    country = p.get("geonunit") or p.get("admin")
    if not country:
        sys.exit(f"Province without a country: {p.get('adm1_code')}")
    if country == "United States of America":
        country = "United States"
    return ", ".join(dict.fromkeys(name for name in (region, country) if name))


def sea_name(p):
    return p.get("name_en") or p.get("name") or ""


def runs_of(geometry):
    """(row, first column, end column) for the cells whose centers the geometry covers."""
    polygons = [geometry["coordinates"]] if geometry["type"] == "Polygon" else geometry["coordinates"]
    crossings = {}
    for polygon in polygons:
        for ring in polygon:
            for (a, b), (c, d) in zip(ring, ring[1:]):
                if b == d:
                    continue
                if b > d:
                    a, b, c, d = c, d, a, b
                for row in range(max(0, math.ceil((b + 90) / STEP - 0.5)), ROWS):
                    y = (row + 0.5) * STEP - 90
                    if y >= d:
                        break
                    crossings.setdefault(row, []).append(a + (c - a) * (y - b) / (d - b))
    for row, xs in crossings.items():
        xs.sort()
        for left, right in zip(xs[::2], xs[1::2]):
            first = max(0, round((left + 180) / STEP))
            end = min(COLUMNS, round((right + 180) / STEP))
            if first < end:
                yield row, first, end


def layer(path, name_of, ids, base):
    """The runs of every row, painted in the file's order."""
    rows = [[] for _ in range(ROWS)]
    with open(path, encoding="utf-8") as file:
        features = json.load(file)["features"]
    for feature in features:
        name = " ".join(name_of(feature["properties"]).split())
        if not name or not feature["geometry"]:
            continue
        number = ids.setdefault(name, base + len(ids) + 1)
        for row, first, end in runs_of(feature["geometry"]):
            rows[row].append((first, end, number))
    return rows


def main(provinces, seas, out):
    land_ids, sea_ids = {}, {}
    land = layer(provinces, land_name, land_ids, 0)
    sea = layer(seas, sea_name, sea_ids, len(land_ids))
    names, coasts, parts = [*land_ids, *sea_ids], {}, []
    empty = array("H", [0]) * COLUMNS
    for row in range(ROWS):
        cells = empty[:]
        edges = {0}

        def paint(first, end, number):
            first, end = max(0, first), min(COLUMNS, end)
            cells[first:end] = array("H", [number]) * (end - first)
            edges.update((first, end))

        for run in sea[row]:
            paint(*run)
        water = cells[:]
        # The land around, farthest first, so that the nearest shows.
        for dy in sorted(range(-COAST, COAST + 1), key=abs, reverse=True):
            if 0 <= row + dy < ROWS:
                reach = math.isqrt(COAST * COAST - dy * dy)
                for first, end, number in land[row + dy]:
                    paint(first - reach, end + reach, number)
        for first, end, number in land[row]:
            paint(first, end, number)
            water[first:end] = empty[first:end]
        runs = []
        for edge in sorted(edges - {COLUMNS}):
            number = cells[edge]
            if 0 < number <= len(land_ids) and water[edge]:
                coast = f"{names[number - 1]}\t{names[water[edge] - 1]}"
                number = coasts.setdefault(coast, len(names) + len(coasts) + 1)
            if not runs or number != runs[-1][1]:
                runs.append((edge, number))
        parts.append(struct.pack("<H", len(runs)))
        for (start, number), (end, _) in zip(runs, [*runs[1:], (COLUMNS, 0)]):
            parts.append(struct.pack("<HH", end - start, number))
    lines = "\n".join([*names, *coasts]).encode()
    parts[:0] = [struct.pack("<4sHHI", b"RGN1", len(land_ids), len(sea_ids), len(lines)), lines]
    with open(out, "wb") as file:
        file.write(b"".join(parts))


if __name__ == "__main__":
    main(*sys.argv[1:])
