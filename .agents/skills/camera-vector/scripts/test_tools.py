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

    def test_photo_closeups_place_draft_and_reject_bad_regions(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            photo, draft = root / "photo.png", root / "draft.png"
            cv2.imwrite(str(photo), np.full((100, 200, 3), 20, np.uint8))
            lines = np.full((250, 450), 255, np.uint8)
            lines[108:113, :] = 0  # photo row 50 at scale 2, offset 10
            cv2.imwrite(str(draft), lines)
            command = [sys.executable, str(SCRIPTS / "photo_closeups.py"), str(photo)]
            subprocess.run(command + [str(root / "out"), "--region", "mid", "30", "35", "60", "30", "--zoom", "4",
                                      "--draft", str(draft), "--place", "2", "10", "10"], check=True, capture_output=True)
            view = cv2.imread(str(root / "out" / "mid.png"))
            self.assertEqual(view.shape, (120, 240, 3))
            self.assertEqual(view[60, 100].tolist(), [255, 200, 0])
            self.assertGreater(int(view[30, 100, 0]), 60)
            outside = subprocess.run(command + [str(root / "bad"), "--region", "edge", "150", "0", "60", "30"], capture_output=True)
            self.assertNotEqual(outside.returncode, 0)
            self.assertFalse((root / "bad").exists())

    def test_score_likeness_accepts_match_and_rejects_wrong_top(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            photo = np.full((200, 300, 3), 255, np.uint8)
            cv2.rectangle(photo, (50, 60), (250, 170), (20, 20, 20), -1)
            cv2.rectangle(photo, (120, 30), (180, 60), (20, 20, 20), -1)
            cv2.imwrite(str(root / "photo.png"), photo)
            tops = {"good": 30, "bad": 58}
            passes = {}
            for name, top in tops.items():
                draft = np.full((440, 640), 255, np.uint8)
                outline = np.array([[50, 60], [120, 60], [120, top], [180, top], [180, 60], [250, 60], [250, 170], [50, 170]])
                cv2.polylines(draft, [outline * 2 + 20], True, 0, 8)
                cv2.imwrite(str(root / f"{name}.png"), draft)
                result = subprocess.run([sys.executable, str(SCRIPTS / "score_likeness.py"), str(root / "photo.png"),
                                         str(root / f"{name}.png"), "--place", "2", "20", "20", "--stroke", "8"],
                                        check=True, capture_output=True, text=True)
                passes[name] = json.loads(result.stdout)["outline_passes"]
            self.assertEqual(passes, {"good": True, "bad": False})

    def test_draw_kit_stops_lines_at_the_lens(self):
        with tempfile.TemporaryDirectory() as tmp:
            svg = Path(tmp) / "camera.svg"
            code = ("import sys; sys.path.insert(0, sys.argv[1]); from draw_kit import *; import draw_kit\n"
                    "setup((0, 0, 1000, 750), (500, 400, 200))\n"
                    "main, fine, tiny = lens()\n"
                    "p = draw_kit.behind('M100 400 H900')\n"
                    "ends = [float(v) for v in re.findall(r'-?[\\d.]+', p)]\n"
                    "gap = 200 + 1.25 / draw_kit.S\n"
                    "want = [*f(100, 400), *f(500 - gap, 400), *f(500 + gap, 400), *f(900, 400)]\n"
                    "assert len(ends) == 8 and all(abs(a - b) < 0.11 for a, b in zip(ends, want)), (ends, want)\n"
                    "write(sys.argv[2], main, fine + [('seam', p)], tiny)\n")
            result = subprocess.run([sys.executable, "-c", code, str(SCRIPTS), str(svg)], capture_output=True, text=True)
            self.assertEqual(result.returncode, 0, result.stderr)
            self.assertEqual(len(result.stdout.split()), 3)
            self.assertEqual(svg.read_text().count("stroke-width"), 3)


if __name__ == "__main__":
    unittest.main()
