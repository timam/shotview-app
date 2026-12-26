import json
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest

import cv2
import numpy as np

SCRIPT = Path(__file__).with_name("find_camera_icon.py")


def camera(image, x, y):
    cv2.rectangle(image, (x, y+14), (x+120, y+80), (15, 25, 35), 2)
    cv2.line(image, (x+45, y+14), (x+55, y+2), (15, 25, 35), 2)
    cv2.line(image, (x+55, y+2), (x+85, y+2), (15, 25, 35), 2)
    cv2.line(image, (x+85, y+2), (x+95, y+14), (15, 25, 35), 2)
    cv2.circle(image, (x+75, y+48), 30, (15, 25, 35), 2)
    cv2.circle(image, (x+75, y+48), 23, (15, 25, 35), 2)
    cv2.circle(image, (x+75, y+48), 12, (15, 25, 35), 2)


class DetectionTests(unittest.TestCase):
    def run_detection(self, image, root, name, region=None):
        source = root / f"{name}.png"
        output = root / f"{name}-output"
        cv2.imwrite(str(source), image)
        command = [sys.executable, str(SCRIPT), str(source), str(output)]
        if region is not None:
            command += ["--region", *map(str, region)]
        result = subprocess.run(command, capture_output=True, text=True, check=True)
        return json.loads((output / "candidates.json").read_text()), output, result, command

    def test_none_multiple_and_text_distractors(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            image = np.full((250, 450, 3), 245, np.uint8)
            cv2.putText(image, "CANON R6 2026", (15, 220), cv2.FONT_HERSHEY_SIMPLEX, 1.2, (0, 0, 0), 2)
            data, _, _, _ = self.run_detection(image, root, "none")
            self.assertEqual(data["candidates"], [])
            camera(image, 20, 30)
            camera(image, 220, 40)
            data, output, _, command = self.run_detection(image, root, "two")
            self.assertEqual(len(data["candidates"]), 2)
            self.assertTrue((output / "candidate-01.png").exists())
            self.assertTrue((output / "candidate-02.png").exists())
            self.assertTrue((output / "candidates.png").exists())
            self.assertNotEqual(subprocess.run(command, capture_output=True).returncode, 0)

    def test_large_page_background_is_not_a_candidate(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            image = np.full((300, 500, 3), 245, np.uint8)
            cv2.rectangle(image, (0, 0), (499, 299), (20, 20, 20), 5)
            camera(image, 300, 100)
            data, _, _, _ = self.run_detection(image, root, "page")
            self.assertEqual(len(data["candidates"]), 1)
            self.assertGreater(data["candidates"][0]["ink_box"][0], 250)

    def test_light_antialiased_small_camera(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            large = np.full((220, 320, 3), 245, np.uint8)
            camera(large, 50, 50)
            small = cv2.resize(large, (160, 110), interpolation=cv2.INTER_AREA)
            small[small < 180] = 180
            data, _, _, _ = self.run_detection(small, root, "small")
            self.assertTrue(any(c["ink_box"][2] >= 58 and c["ink_box"][3] >= 38
                                for c in data["candidates"]))

    def test_tall_camera_body(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            image = np.full((240, 300, 3), 245, np.uint8)
            cv2.rectangle(image, (50, 40), (170, 180), (15, 25, 35), 2)
            cv2.circle(image, (115, 100), 35, (15, 25, 35), 2)
            cv2.circle(image, (115, 100), 25, (15, 25, 35), 2)
            data, _, _, _ = self.run_detection(image, root, "tall")
            self.assertTrue(any(c["ink_box"][2] >= 120 and c["ink_box"][3] >= 140
                                for c in data["candidates"]))

    def test_region_and_clipped_candidate(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            image = np.full((200, 320, 3), 245, np.uint8)
            camera(image, 30, 30)
            data, _, _, _ = self.run_detection(image, root, "region", [20, 20, 140, 110])
            self.assertEqual(len(data["candidates"]), 1)
            self.assertFalse(data["candidates"][0]["touches_region_edge"])
            data, _, _, _ = self.run_detection(image, root, "clipped", [50, 20, 110, 110])
            self.assertTrue(not data["candidates"] or all(c["touches_region_edge"] for c in data["candidates"]))
            source = root / "region.png"
            bad = [sys.executable, str(SCRIPT), str(source), str(root / "invalid"),
                   "--region", "-1", "0", "100", "100"]
            self.assertNotEqual(subprocess.run(bad, capture_output=True).returncode, 0)
            transparent = np.zeros((80, 120, 4), np.uint8)
            cv2.imwrite(str(root / "transparent.png"), transparent)
            bad = [sys.executable, str(SCRIPT), str(root / "transparent.png"), str(root / "alpha")]
            self.assertNotEqual(subprocess.run(bad, capture_output=True).returncode, 0)


if __name__ == "__main__":
    unittest.main()
