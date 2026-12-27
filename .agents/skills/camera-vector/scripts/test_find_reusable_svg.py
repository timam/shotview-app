#!/usr/bin/env python3
"""Integration checks for ranking and reviewed reuse mappings."""
import json
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest
from types import SimpleNamespace
from unittest.mock import patch

import find_reusable_svg as reuse

HERE = Path(__file__).resolve().parent
TOOL = HERE / 'find_reusable_svg.py'


class ReuseToolTest(unittest.TestCase):
    def test_rank_review_record_and_reject_stale_or_conflicting_mapping(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            assets = root / 'sony'
            assets.mkdir()
            good = assets / 'good.svg'
            good.write_text('<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 100 100"><circle cx="50" cy="50" r="30" fill="none" stroke="black" stroke-width="5"/></svg>')
            (assets / 'other.svg').write_text('<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 100 100"><rect x="10" y="10" width="20" height="20" fill="black"/></svg>')
            ref = root / 'reference.png'
            subprocess.run([sys.executable, str(HERE / 'render_svg.py'), str(good), str(ref), '100', '100'], check=True)
            study = root / 'study'
            subprocess.run([sys.executable, str(TOOL), 'scan', str(ref), str(assets), str(study)], check=True)
            report = json.loads((study / 'ranking.json').read_text())
            self.assertEqual(report['ranking'][0]['file'], 'good.svg')
            self.assertEqual(report['ranking'][0]['iou_percent'], 100)
            self.assertTrue((study / 'comparison' / 'difference.png').exists())
            self.assertFalse((assets / 'model-illustrations.json').exists())
            catalog = root / 'catalog.csv'
            catalog.write_text('id,manufacturer\nsony/example,Sony\n')
            command = [sys.executable, str(TOOL), 'accept', str(study), '--model', 'sony/example', '--catalog', str(catalog)]
            self.assertNotEqual(subprocess.run(command, capture_output=True).returncode, 0)
            subprocess.run(command + ['--reviewed'], check=True)
            manifest = assets / 'model-illustrations.json'
            self.assertEqual(json.loads(manifest.read_text()), {'sony/example': 'good.svg'})
            manifest.write_text('{"sony/example": "other.svg"}')
            self.assertNotEqual(subprocess.run(command + ['--reviewed'], capture_output=True).returncode, 0)
            self.assertEqual(json.loads(manifest.read_text())['sony/example'], 'other.svg')
            report['ranking'][0]['iou_percent'] = 79.999
            (study / 'ranking.json').write_text(json.dumps(report))
            self.assertNotEqual(subprocess.run(command + ['--reviewed'], capture_output=True).returncode, 0)
            report['ranking'][0]['iou_percent'] = 100
            (study / 'ranking.json').write_text(json.dumps(report))
            good.write_text(good.read_text() + '\n')
            self.assertNotEqual(subprocess.run(command + ['--reviewed'], capture_output=True).returncode, 0)
            self.assertNotEqual(subprocess.run([sys.executable, str(TOOL), 'scan', str(ref), str(assets), str(study)], capture_output=True).returncode, 0)

    def test_batch_scores_each_reference_and_accepts_independently(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            assets = root / 'sony'
            assets.mkdir()
            circle = assets / 'circle.svg'
            square = assets / 'square.svg'
            circle.write_text('<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 100 100"><circle cx="50" cy="50" r="30" fill="black"/></svg>')
            square.write_text('<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 100 100"><rect x="10" y="10" width="20" height="20" fill="black"/></svg>')
            refs = [root / 'circle.png', root / 'square.png', root / 'small.png']
            for svg, ref, size in zip((circle, square, circle), refs, (100, 100, 80)):
                subprocess.run([sys.executable, str(HERE / 'render_svg.py'), str(svg), str(ref), str(size), str(size)], check=True)
            studies = [root / 'circle-study', root / 'square-study', root / 'small-study']
            manifest = root / 'jobs.json'
            manifest.write_text(json.dumps([{'reference': str(ref), 'output': str(study)}
                                            for ref, study in zip(refs, studies)]))
            command = [sys.executable, str(TOOL), 'scan-batch', str(manifest), str(assets)]
            actual_run = subprocess.run
            render_calls = []
            def track_render(command, *args, **kwargs):
                if str(HERE / 'render_svg.py') in command:
                    render_calls.append(command)
                return actual_run(command, *args, **kwargs)
            with patch.object(reuse.subprocess, 'run', side_effect=track_render):
                reuse.scan_batch(SimpleNamespace(jobs=manifest, assets=assets, background='#f5f5f5'))
            self.assertEqual(len(render_calls), 2)
            for study, expected in zip(studies, ('circle.svg', 'square.svg', 'circle.svg')):
                report = json.loads((study / 'ranking.json').read_text())
                self.assertEqual(report['ranking'][0]['file'], expected)
                self.assertEqual(report['ranking'][0]['iou_percent'], 100)
                self.assertTrue((study / 'comparison' / 'difference.png').exists())
            catalog = root / 'catalog.csv'
            catalog.write_text('id,manufacturer\nsony/circle,Sony\nsony/square,Sony\nsony/small,Sony\n')
            for study, model in zip(studies, ('sony/circle', 'sony/square', 'sony/small')):
                subprocess.run([sys.executable, str(TOOL), 'accept', str(study), '--model', model,
                                '--catalog', str(catalog), '--reviewed'], check=True)
            self.assertEqual(json.loads((assets / 'model-illustrations.json').read_text()),
                             {'sony/circle': 'circle.svg', 'sony/square': 'square.svg', 'sony/small': 'circle.svg'})
            self.assertNotEqual(subprocess.run(command, capture_output=True).returncode, 0)
            duplicate = root / 'duplicate'
            manifest.write_text(json.dumps([{'reference': str(ref), 'output': str(duplicate)} for ref in refs]))
            self.assertNotEqual(subprocess.run(command, capture_output=True).returncode, 0)
            self.assertFalse(duplicate.exists())
            race_study = root / 'race-study'
            manifest.write_text(json.dumps([{'reference': str(refs[0]), 'output': str(race_study)}]))
            def change_during_compare(command, *args, **kwargs):
                if str(HERE / 'compare_images.py') in command:
                    refs[0].write_bytes(refs[1].read_bytes())
                return actual_run(command, *args, **kwargs)
            with patch.object(reuse.subprocess, 'run', side_effect=change_during_compare):
                with self.assertRaisesRegex(ValueError, 'reference changed during comparison'):
                    reuse.scan_batch(SimpleNamespace(jobs=manifest, assets=assets, background='#f5f5f5'))
            self.assertFalse(race_study.exists())

    def test_cross_brand_review_stays_within_sibling_manufacturer_directories(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            canon = root / 'canon'
            sony = root / 'sony'
            nikon = root / 'nikon'
            canon.mkdir()
            sony.mkdir()
            nikon.mkdir()
            asset = canon / 'shared.svg'
            svg = '<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 100 100"><circle cx="50" cy="50" r="30" fill="none" stroke="black" stroke-width="5"/></svg>'
            asset.write_text(svg)
            ref = root / 'reference.png'
            subprocess.run([sys.executable, str(HERE / 'render_svg.py'), str(asset), str(ref), '100', '100'], check=True)
            study = root / 'study'
            subprocess.run([sys.executable, str(TOOL), 'scan', str(ref), str(canon), str(study)], check=True)
            catalog = root / 'catalog.csv'
            catalog.write_text('id,manufacturer\nsony/example,Sony\ncanon/example,Canon\nnikon/example,Nikon\n')
            command = [sys.executable, str(TOOL), 'accept', str(study), '--model', 'sony/example',
                       '--catalog', str(catalog), '--model-assets', str(sony), '--reviewed']
            rejected = subprocess.run(command, capture_output=True, text=True)
            self.assertNotEqual(rejected.returncode, 0)
            self.assertIn('Sony models must reuse illustrations from the Sony folder', rejected.stderr)
            self.assertFalse((sony / 'model-illustrations.json').exists())
            command[command.index('sony/example')] = 'nikon/example'
            command[command.index(str(sony))] = str(nikon)
            subprocess.run(command, check=True)
            manifest = nikon / 'model-illustrations.json'
            self.assertEqual(json.loads(manifest.read_text()), {'nikon/example': '../canon/shared.svg'})
            self.assertFalse((canon / 'model-illustrations.json').exists())
            subprocess.run(command, check=True)  # accepting the same mapping is idempotent
            manifest.write_text('{"nikon/example": "different.svg"}')
            self.assertNotEqual(subprocess.run(command, capture_output=True).returncode, 0)
            self.assertEqual(json.loads(manifest.read_text())['nikon/example'], 'different.svg')
            unrelated = root / 'elsewhere' / 'nikon'
            unrelated.mkdir(parents=True)
            misplaced = command.copy()
            misplaced[misplaced.index('--model-assets') + 1] = str(unrelated)
            outside = subprocess.run(misplaced, capture_output=True, text=True)
            self.assertNotEqual(outside.returncode, 0)
            self.assertIn('sibling manufacturer folders', outside.stderr)
            self.assertFalse((unrelated / 'model-illustrations.json').exists())
            external = root / 'outside.svg'
            external.write_text(svg)
            asset.unlink()
            asset.symlink_to(external)
            escape = subprocess.run(command, capture_output=True, text=True)
            self.assertNotEqual(escape.returncode, 0)
            self.assertIn('invalid candidate path', escape.stderr)
            self.assertEqual(json.loads(manifest.read_text())['nikon/example'], 'different.svg')


if __name__ == '__main__':
    unittest.main()
