"""I1 check: tools accept the pinned binary and reject anything else."""
import os
import shutil
import sys
import tempfile
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent.parent / "tools"))
import wbre_config  # noqa: E402


class TestTargetPin(unittest.TestCase):
    def setUp(self):
        self.cfg = wbre_config.load()
        self.real = wbre_config.require_target(self.cfg)

    def test_pinned_binary_accepted(self):
        self.assertTrue(self.real.is_file())

    def test_corrupted_copy_rejected(self):
        with tempfile.TemporaryDirectory() as d:
            copy = Path(d) / self.real.name
            shutil.copyfile(self.real, copy)
            with copy.open("r+b") as f:
                f.seek(0x1000)
                b = f.read(1)
                f.seek(0x1000)
                f.write(bytes([b[0] ^ 0xFF]))
            cfg = dict(self.cfg, paths=dict(self.cfg["paths"], game_dir=d))
            with self.assertRaises(wbre_config.TargetMismatch):
                wbre_config.require_target(cfg)

    def test_missing_game_dir_rejected(self):
        cfg = dict(self.cfg, paths={})
        with self.assertRaises(wbre_config.TargetMismatch):
            wbre_config.require_target(cfg)


if __name__ == "__main__":
    unittest.main()
