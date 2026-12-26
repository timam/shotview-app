#!/usr/bin/env python3
"""Integration checks for ranking and reviewed reuse mappings."""
import json
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest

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

    def test_cross_brand_review_stays_within_sibling_manufacturer_directories(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            canon = root / 'canon'
            sony = root / 'sony'
            canon.mkdir()
            sony.mkdir()
            asset = canon / 'shared.svg'
            svg = '<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 100 100"><circle cx="50" cy="50" r="30" fill="none" stroke="black" stroke-width="5"/></svg>'
            asset.write_text(svg)
            ref = root / 'reference.png'
            subprocess.run([sys.executable, str(HERE / 'render_svg.py'), str(asset), str(ref), '100', '100'], check=True)
            study = root / 'study'
            subprocess.run([sys.executable, str(TOOL), 'scan', str(ref), str(canon), str(study)], check=True)
            catalog = root / 'catalog.csv'
            catalog.write_text('id,manufacturer\nsony/example,Sony\ncanon/example,Canon\n')
            command = [sys.executable, str(TOOL), 'accept', str(study), '--model', 'sony/example',
                       '--catalog', str(catalog), '--model-assets', str(sony), '--reviewed']
            subprocess.run(command, check=True)
            manifest = sony / 'model-illustrations.json'
            self.assertEqual(json.loads(manifest.read_text()), {'sony/example': '../canon/shared.svg'})
            self.assertFalse((canon / 'model-illustrations.json').exists())
            subprocess.run(command, check=True)  # accepting the same mapping is idempotent
            manifest.write_text('{"sony/example": "different.svg"}')
            self.assertNotEqual(subprocess.run(command, capture_output=True).returncode, 0)
            self.assertEqual(json.loads(manifest.read_text())['sony/example'], 'different.svg')
            unrelated = root / 'elsewhere' / 'sony'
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
            self.assertEqual(json.loads(manifest.read_text())['sony/example'], 'different.svg')


if __name__ == '__main__':
    unittest.main()
