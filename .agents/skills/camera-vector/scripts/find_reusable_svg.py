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


def scan_many(jobs, assets, background):
    candidates = sorted(assets.glob('*.svg'))
    if not candidates:
        raise ValueError('no SVG candidates found')
    outputs = [output.resolve() for _, output in jobs]
    if (len(set(outputs)) != len(outputs)
            or any(output.exists() for _, output in jobs)
            or any(a in b.parents for a in outputs for b in outputs if a != b)):
        raise ValueError('output directories must be new, unique, and non-overlapping')
    references = []
    for reference_path, output in jobs:
        reference_hash = digest(reference_path)
        reference = load(reference_path)
        if digest(reference_path) != reference_hash:
            raise ValueError('reference changed during scan; retry')
        if np.any(reference[:, :, 3] != 255):
            raise ValueError('reference must have an opaque background')
        ref_ink = cv2.cvtColor(reference, cv2.COLOR_BGRA2GRAY) < 200
        if not np.any(ref_ink):
            raise ValueError('reference contains no foreground ink')
        references.append((reference_path, output, reference, ref_ink, reference_hash))

    with tempfile.TemporaryDirectory() as temporary:
        temp = Path(temporary)
        renders = {}
        hashes = {svg: digest(svg) for svg in candidates}
        for reference_path, output, reference, ref_ink, reference_hash in references:
            height, width = reference.shape[:2]
            size = (width, height)
            if size not in renders:
                directory = temp / f'{width}x{height}'
                directory.mkdir()
                render_jobs = [{'svg': str(svg.resolve()), 'output': str(directory / f'{i}.png')}
                               for i, svg in enumerate(candidates)]
                batch = directory / 'batch.json'
                batch.write_text(json.dumps(render_jobs))
                subprocess.run([sys.executable, str(SCRIPTS / 'render_svg.py'), '--batch', str(batch),
                                '--size', str(width), str(height), '--background', background], check=True)
                if any(digest(svg) != hashes[svg] for svg in candidates):
                    raise ValueError('candidate changed during scan; retry')
                renders[size] = [load(directory / f'{i}.png') for i in range(len(candidates))]
            ranking = []
            for i, (svg, rendered) in enumerate(zip(candidates, renders[size])):
                if rendered.shape != reference.shape or np.any(rendered[:, :, 3] != 255):
                    raise ValueError(f'invalid render: {svg.name}')
                ink = cv2.cvtColor(rendered, cv2.COLOR_BGRA2GRAY) < 200
                intersection = int(np.count_nonzero(ref_ink & ink))
                union = int(np.count_nonzero(ref_ink | ink))
                ranking.append({'file': svg.name, 'iou_percent': 100 * intersection / union,
                                'different_pixels': int(np.count_nonzero(np.any(reference != rendered, axis=2))),
                                'sha256': hashes[svg], '_index': i})
            ranking.sort(key=lambda row: (-row['iou_percent'], row['different_pixels'], row['file']))
            best = ranking[0]
            if digest(reference_path) != reference_hash or any(digest(svg) != hashes[svg] for svg in candidates):
                raise ValueError('reference or candidate changed during scan; retry')
            output.mkdir(parents=True)
            try:
                rendered_path = output / 'render.png'
                rendered_path.write_bytes((temp / f'{width}x{height}' / f"{best['_index']}.png").read_bytes())
                subprocess.run([sys.executable, str(SCRIPTS / 'compare_images.py'),
                                str(reference_path), str(rendered_path), str(output / 'comparison')], check=True)
                if digest(reference_path) != reference_hash:
                    raise ValueError('reference changed during comparison; retry')
                for row in ranking:
                    del row['_index']
                report = {'reference': str(reference_path.resolve()), 'reference_sha256': reference_hash,
                          'assets': str(assets.resolve()), 'threshold': 200,
                          'background': background, 'ranking': ranking}
                (output / 'ranking.json').write_text(json.dumps(report, indent=2) + '\n')
            except Exception:
                import shutil
                shutil.rmtree(output)
                raise
            for row in ranking:
                print(f"{row['iou_percent']:.2f}%  {row['different_pixels']:6d} different pixels  {row['file']}")
            print('Review the reference model label, render, overlay and difference before accepting.')


def scan(args):
    scan_many([(args.reference, args.output)], args.assets, args.background)


def scan_batch(args):
    entries = json.loads(args.jobs.read_text())
    if (not isinstance(entries, list) or not entries
            or any(not isinstance(entry, dict) or not isinstance(entry.get('reference'), str)
                   or not entry['reference'] or not isinstance(entry.get('output'), str)
                   or not entry['output'] for entry in entries)):
        raise ValueError('batch must be a nonempty list of reference/output path objects')
    scan_many([(Path(entry['reference']), Path(entry['output'])) for entry in entries],
              args.assets, args.background)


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
    if model_dir.name == 'sony' and asset_dir != model_dir:
        raise ValueError('Sony models must reuse illustrations from the Sony folder')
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
    batch = sub.add_parser('scan-batch', help='rank existing SVGs against multiple aligned references')
    batch.add_argument('jobs', type=Path, help='JSON list of reference/output path pairs')
    batch.add_argument('assets', type=Path)
    batch.add_argument('--background', default='#f5f5f5')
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
        {'scan': scan, 'scan-batch': scan_batch, 'accept': accept}[args.command](args)
    except (OSError, ValueError, KeyError, IndexError, subprocess.CalledProcessError) as error:
        parser.exit(1, f'error: {error}\n')


if __name__ == '__main__':
    main()
