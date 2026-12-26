import json
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest

import cv2
import numpy as np

SCRIPTS = Path(__file__).resolve().parent


class ToolTests(unittest.TestCase):
    def test_batch_render_matches_single_and_rejects_bad_manifests(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            svg = root / "camera.svg"
            svg.write_text('<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 100 50"><circle cx="35" cy="25" r="17" stroke="#172235" stroke-width="2" fill="none"/></svg>')
            single = root / "single.png"
            command = [sys.executable, str(SCRIPTS / "render_svg.py")]
            subprocess.run(command + [str(svg), str(single), "100", "100"], check=True, capture_output=True)
            manifest = root / "batch.json"
            outputs = [root / "one.png", root / "two.png"]
            manifest.write_text(json.dumps([{"svg": str(svg), "output": str(path)} for path in outputs]))
            subprocess.run(command + ["--batch", str(manifest), "--size", "100", "100"], check=True, capture_output=True)
            for path in outputs:
                self.assertTrue(np.array_equal(cv2.imread(str(single), cv2.IMREAD_UNCHANGED),
                                               cv2.imread(str(path), cv2.IMREAD_UNCHANGED)))
            duplicate = root / "duplicate.png"
            manifest.write_text(json.dumps([{"svg": str(svg), "output": str(duplicate)}] * 2))
            self.assertNotEqual(subprocess.run(command + ["--batch", str(manifest), "--size", "100", "100"], capture_output=True).returncode, 0)
            self.assertFalse(duplicate.exists())
            manifest.write_text(json.dumps([{"svg": str(svg), "output": str(duplicate)},
                                            {"svg": str(svg), "output": str(root / "absent" / "out.png")}]))
            self.assertNotEqual(subprocess.run(command + ["--batch", str(manifest), "--size", "100", "100"], capture_output=True).returncode, 0)
            self.assertFalse(duplicate.exists())
            missing = root / "missing.svg"
            manifest.write_text(json.dumps([{"svg": str(svg), "output": str(duplicate)},
                                            {"svg": str(missing), "output": str(root / "missing.png")}]))
            self.assertNotEqual(subprocess.run(command + ["--batch", str(manifest), "--size", "100", "100"], capture_output=True).returncode, 0)
            self.assertFalse(duplicate.exists())

    def test_preparation_rendering_and_fitting(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            svg = root / "circle.svg"
            svg.write_text('<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 100 100"><circle cx="50" cy="50" r="25" stroke="#171717" stroke-width="4" fill="none"/></svg>')
            render = root / "render.png"
            subprocess.run([sys.executable, str(SCRIPTS / "render_svg.py"), str(svg), str(render), "100", "100"], check=True, capture_output=True)
            self.assertEqual(cv2.imread(str(render)).shape, (100, 100, 3))
            reference = root / "reference.png"
            subprocess.run([sys.executable, str(SCRIPTS / "prepare_reference.py"), str(render), str(reference), "--crop", "0", "0", "100", "100", "--size", "100", "100"], check=True, capture_output=True)
            command = [sys.executable, str(SCRIPTS / "fit_circles.py"), str(reference), "--center", "50", "50", "--radii", "25", "--region", "10", "10", "80", "80", "--width", "4"]
            result = subprocess.run(command, check=True, capture_output=True, text=True)
            measurements = json.loads(result.stdout)
            self.assertTrue(measurements["converged"])
            self.assertAlmostEqual(measurements["radii"][0], 25, delta=1)
            command = [sys.executable, str(SCRIPTS / "fit_ellipses.py"), str(reference), "--center", "50", "50", "--radii-x", "25", "--radii-y", "25", "--region", "10", "10", "80", "80", "--width", "4"]
            measurements = json.loads(subprocess.run(command, check=True, capture_output=True, text=True).stdout)
            self.assertTrue(measurements["converged"])
            self.assertAlmostEqual(measurements["radii_x"][0], 25, delta=1)
            self.assertAlmostEqual(measurements["radii_y"][0], 25, delta=1)
            self.assertNotEqual(subprocess.run([sys.executable, str(SCRIPTS / "prepare_reference.py"), str(render), str(reference), "--crop", "0", "0", "100", "100", "--size", "100", "100"], capture_output=True).returncode, 0)

    def test_analysis_and_comparison(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            (root / "clone/data/images").mkdir(parents=True)
            image = np.full((80, 100, 3), 255, np.uint8)
            cv2.circle(image, (50, 40), 20, (0, 0, 0), 2)
            cv2.imwrite(str(root / "clone/data/images/test.png"), image)
            database = root / "database.json"
            database.write_text(json.dumps([{"Brand": "Test", "Model": "One", "image_file": "data/images/test.png"}]))
            command = [sys.executable, str(SCRIPTS / "analyze_photo.py"), "Test", "One", str(root / "analysis"), "--database", str(database), "--clone", str(root / "clone")]
            subprocess.run(command, check=True, capture_output=True)
            self.assertEqual(json.loads((root / "analysis/measurements.json").read_text())["image_size_px"], [100, 80])
            self.assertTrue((root / "analysis/edges.png").is_file())
            self.assertNotEqual(subprocess.run(command, capture_output=True).returncode, 0)

            reference = root / "reference.png"
            render = root / "render.png"
            cv2.imwrite(str(reference), image)
            cv2.imwrite(str(render), image)
            command = [sys.executable, str(SCRIPTS / "compare_images.py"), str(reference), str(render)]
            result = subprocess.run(command + [str(root / "same")], check=True, capture_output=True, text=True)
            self.assertIn("Different pixels: 0 / 8000; exact: yes", result.stdout)
            image[0, 0] = (0, 0, 0)
            cv2.imwrite(str(render), image)
            result = subprocess.run(command + [str(root / "different")], check=True, capture_output=True, text=True)
            self.assertIn("Different pixels: 1 / 8000; exact: no", result.stdout)
            cv2.imwrite(str(render), image[:40])
            self.assertNotEqual(subprocess.run(command + [str(root / "wrong-size")], capture_output=True).returncode, 0)

    def test_marking(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            reference, render = root / "reference.png", root / "render.png"
            image = np.full((4, 4, 3), 255, np.uint8)
            image[0, 0] = 0
            cv2.imwrite(str(reference), image)
            cv2.imwrite(str(render), image)
            command = [sys.executable, str(SCRIPTS / "mark_match.py"), str(reference), str(render)]
            result = subprocess.run(command, check=True, capture_output=True, text=True)
            self.assertIn("Foreground overlap (IoU): 100.00%", result.stdout)
            image[0, 1] = 0
            cv2.imwrite(str(render), image)
            result = subprocess.run(command, check=True, capture_output=True, text=True)
            self.assertIn("Foreground overlap (IoU): 50.00%", result.stdout)
            image[:] = 255
            cv2.imwrite(str(reference), image)
            cv2.imwrite(str(render), image)
            self.assertNotEqual(subprocess.run(command, capture_output=True).returncode, 0)
            cv2.imwrite(str(render), image[:2])
            self.assertNotEqual(subprocess.run(command, capture_output=True).returncode, 0)


if __name__ == "__main__":
    unittest.main()
