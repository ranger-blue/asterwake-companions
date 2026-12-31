import sys
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
import fixes


class FixesTest(unittest.TestCase):
    def test_every_replacement_still_finds_its_upstream_text_once(self):
        for title, replacements in fixes.REPLACEMENTS.items():
            for name, old, _ in replacements:
                text = (ROOT / "upstream/companions/packages" / title / name).read_text()
                self.assertEqual(text.count(old), 1, f"{title}/{name}")

    def test_a_changed_upstream_text_stops_the_build(self):
        with tempfile.TemporaryDirectory() as folder:
            (Path(folder) / "stage.h").write_text("changed")
            with self.assertRaises(SystemExit):
                fixes.apply(Path(folder), "040074A01BF12000")
