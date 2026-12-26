import importlib.util
from pathlib import Path
import subprocess
import tempfile
import unittest
from unittest.mock import patch

spec = importlib.util.spec_from_file_location('capture_screen', Path(__file__).with_name('capture_screen.py'))
module = importlib.util.module_from_spec(spec)
spec.loader.exec_module(module)


class CaptureTests(unittest.TestCase):
    def test_capture_validates_and_never_overwrites(self):
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / 'screen.png'
            def run(args, **kwargs):
                self.assertEqual(args[3], '2')
                Path(args[-1]).write_bytes(b'\x89PNG\r\n\x1a\ncontent')
                return subprocess.CompletedProcess(args, 0, '', '')
            with patch.object(module.sys, 'platform', 'darwin'), patch.object(module.subprocess, 'run', side_effect=run):
                module.capture(path, display=2)
                self.assertTrue(path.read_bytes().startswith(b'\x89PNG'))
                with self.assertRaisesRegex(ValueError, 'already exists'):
                    module.capture(path)
                self.assertEqual(path.read_bytes(), b'\x89PNG\r\n\x1a\ncontent')

    def test_failure_removes_only_new_output(self):
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / 'screen.png'
            failure = subprocess.CompletedProcess([], 1, '', 'permission denied')
            with patch.object(module.sys, 'platform', 'darwin'), patch.object(module.subprocess, 'run', return_value=failure):
                with self.assertRaisesRegex(ValueError, 'permission denied'):
                    module.capture(path)
            self.assertFalse(path.exists())


if __name__ == '__main__':
    unittest.main()
