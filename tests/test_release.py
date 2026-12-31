import json
import sys
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
import release


class VersionTest(unittest.TestCase):
    def test_the_first_release_is_1_0_0(self):
        self.assertEqual(release.next_version("1.0.0", "major", []), "1.0.0")
        with self.assertRaises(ValueError):
            release.next_version("1.4.6", "patch", [])

    def test_each_kind_takes_one_step_from_the_last_release(self):
        done = ["1.0.0", "1.4.3", "1.2.0"]
        self.assertEqual([release.next_version("1.4.3", kind, done) for kind in release.KINDS],
                         ["1.4.4", "1.5.0", "2.0.0"])

    def test_a_number_out_of_step_is_refused(self):
        for current in ("3.1.2", "1.4.2", "1.4.5"):
            with self.assertRaises(ValueError, msg=current):
                release.next_version(current, "patch", ["1.4.3"])
        with self.assertRaises(ValueError):
            release.next_version("1.4", "patch", ["1.4.3"])

    def test_a_number_written_before_a_missing_tag_is_released(self):
        self.assertEqual(release.next_version("1.4.4", "patch", ["1.4.3"]), "1.4.4")

    def test_only_the_tags_of_the_game_count(self):
        tags = ["a-game-v1.0.0", "a-game-v1.1.0", "other-a-game-v9.0.0", "a-game-2-v5.0.0", "v3.0.0"]
        self.assertEqual(release.released("a-game", tags), ["1.0.0", "1.1.0"])

    def test_writing_the_version_leaves_the_rest_of_the_file(self):
        text = '{\n  "name": "x",\n  "version": "1.0.0",\n  "game_version": "1",\n  "a": {"b": [1]}\n}\n'
        with tempfile.TemporaryDirectory() as folder:
            path = Path(folder) / "game.json"
            path.write_text(text)
            release.set_version(path, "1.1.0")
            self.assertEqual(path.read_text(), text.replace('"1.0.0"', '"1.1.0"'))

    def test_the_text_of_a_release_names_the_game_version_and_the_checksum(self):
        game = json.loads((ROOT / "games/040074A01BF12000/game.json").read_text())
        notes = release.notes("040074A01BF12000", "1.0.0", "Donkey Kong Bananza", "a.dsmod.zip", "abc")
        for part in ("Donkey Kong Bananza companion 1.0.0", game["game_version"], game["update_number"], "a.dsmod.zip", "abc"):
            self.assertIn(part, notes)


if __name__ == "__main__":
    unittest.main()
