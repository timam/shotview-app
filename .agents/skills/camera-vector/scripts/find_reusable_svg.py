#!/usr/bin/env python3
"""Find reusable camera illustrations and record an explicitly reviewed match."""

import argparse
import csv
import hashlib
import json
import os
from pathlib import Path
import subprocess
import sys
import tempfile

import cv2
import numpy as np

from compare_images import load

SCRIPTS = Path(__file__).resolve().parent


def digest(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def scan(args):
    reference = load(args.reference)
    if np.any(reference[:, :, 3] != 255):
        raise ValueError('reference must have an opaque background')
    ref_ink = cv2.cvtColor(reference, cv2.COLOR_BGRA2GRAY) < 200
    if not np.any(ref_ink):
        raise ValueError('reference contains no foreground ink')
    candidates = sorted(args.assets.glob('*.svg'))
    if not candidates:
        raise ValueError('no SVG candidates found')
    if args.output.exists():
        raise ValueError('output directory already exists')
    height, width = reference.shape[:2]
    with tempfile.TemporaryDirectory() as temporary:
        temp = Path(temporary)
        jobs = [{'svg': str(svg.resolve()), 'output': str(temp / f'{i}.png')}
                for i, svg in enumerate(candidates)]
        batch = temp / 'batch.json'
        batch.write_text(json.dumps(jobs))
        subprocess.run([sys.executable, str(SCRIPTS / 'render_svg.py'), '--batch', str(batch),
                        '--size', str(width), str(height), '--background', args.background], check=True)
        ranking = []
        for i, svg in enumerate(candidates):
            rendered = load(temp / f'{i}.png')
            if rendered.shape != reference.shape or np.any(rendered[:, :, 3] != 255):
                raise ValueError(f'invalid render: {svg.name}')
            ink = cv2.cvtColor(rendered, cv2.COLOR_BGRA2GRAY) < 200
            intersection = int(np.count_nonzero(ref_ink & ink))
            union = int(np.count_nonzero(ref_ink | ink))
            ranking.append({'file': svg.name, 'iou_percent': 100 * intersection / union,
                            'different_pixels': int(np.count_nonzero(np.any(reference != rendered, axis=2))),
                            'sha256': digest(svg), '_index': i})
        ranking.sort(key=lambda row: (-row['iou_percent'], row['different_pixels'], row['file']))
        best = ranking[0]
        args.output.mkdir(parents=True)
        try:
            rendered_path = args.output / 'render.png'
            rendered_path.write_bytes((temp / f"{best['_index']}.png").read_bytes())
            subprocess.run([sys.executable, str(SCRIPTS / 'compare_images.py'),
                            str(args.reference), str(rendered_path), str(args.output / 'comparison')], check=True)
            for row in ranking:
                del row['_index']
            report = {'reference': str(args.reference.resolve()), 'reference_sha256': digest(args.reference),
                      'assets': str(args.assets.resolve()), 'threshold': 200,
                      'background': args.background, 'ranking': ranking}
            (args.output / 'ranking.json').write_text(json.dumps(report, indent=2) + '\n')
        except Exception:
            import shutil
            shutil.rmtree(args.output)
            raise
    for row in ranking:
        print(f"{row['iou_percent']:.2f}%  {row['different_pixels']:6d} different pixels  {row['file']}")
    print('Review the reference model label, render, overlay and difference before accepting.')


def accept(args):
    report = json.loads((args.study / 'ranking.json').read_text())
    if not args.reviewed:
        raise ValueError('confirm model identity and visual comparison using --reviewed')
    best = report['ranking'][0]
    reference = Path(report['reference'])
    asset_dir = Path(report['assets']).resolve(strict=True)
    model_dir = (args.model_assets or asset_dir).resolve(strict=True)
    if not asset_dir.is_dir() or not model_dir.is_dir() or asset_dir.parent != model_dir.parent:
        raise ValueError('source and model directories must be sibling manufacturer folders')
    asset = asset_dir / best['file']
    if (Path(best['file']).name != best['file'] or asset.suffix.lower() != '.svg'
            or not asset.is_file() or asset.resolve().parent != asset_dir):
        raise ValueError('invalid candidate path')
    if digest(reference) != report['reference_sha256'] or digest(asset) != best['sha256']:
        raise ValueError('reference or candidate changed; run a new scan')
    if best['iou_percent'] < 80:
        raise ValueError('best candidate is below the 80% acceptance threshold')
    with args.catalog.open(newline='') as source:
        ids = {row['id'] for row in csv.DictReader(source)}
    if args.model not in ids or args.model.split('/')[0] != model_dir.name:
        raise ValueError('model is not in the catalog for this manufacturer folder')
    if not any(identifier.split('/')[0] == asset_dir.name for identifier in ids):
        raise ValueError('source folder is not a catalog manufacturer')
    relative_asset = Path(os.path.relpath(asset, model_dir)).as_posix()
    manifest = model_dir / 'model-illustrations.json'
    mappings = json.loads(manifest.read_text()) if manifest.exists() else {}
    if not isinstance(mappings, dict) or any(not isinstance(k, str) or not isinstance(v, str)
                                             for k, v in mappings.items()):
        raise ValueError('invalid mapping manifest')
    if args.model in mappings and mappings[args.model] != relative_asset:
        raise ValueError('model already maps to a different illustration')
    mappings[args.model] = relative_asset
    with tempfile.NamedTemporaryFile(mode='w', dir=model_dir, delete=False) as output:
        temp = Path(output.name)
        try:
            json.dump(mappings, output, indent=2)
            output.write('\n')
        except Exception:
            temp.unlink(missing_ok=True)
            raise
    try:
        temp.replace(manifest)
    finally:
        temp.unlink(missing_ok=True)
    print(f"Recorded {args.model} -> {relative_asset} ({best['iou_percent']:.2f}%).")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    sub = parser.add_subparsers(dest='command', required=True)
    find = sub.add_parser('scan', help='rank existing SVGs against an aligned reference')
    find.add_argument('reference', type=Path)
    find.add_argument('assets', type=Path)
    find.add_argument('output', type=Path, help='new study directory')
    find.add_argument('--background', default='#f5f5f5')
    record = sub.add_parser('accept', help='record the top result after visual review')
    record.add_argument('study', type=Path)
    record.add_argument('--model', required=True, help='exact database catalog ID')
    record.add_argument('--catalog', type=Path, required=True)
    record.add_argument('--model-assets', type=Path,
                        help='model manufacturer folder when reusing another manufacturer SVG')
    record.add_argument('--reviewed', action='store_true',
                        help='confirm model label and visual comparison were reviewed')
    args = parser.parse_args()
    try:
        (scan if args.command == 'scan' else accept)(args)
    except (OSError, ValueError, KeyError, IndexError, subprocess.CalledProcessError) as error:
        parser.exit(1, f'error: {error}\n')


if __name__ == '__main__':
    main()
