"""Every game in games/ goes through the build's changes, and stays usable by Banana Native."""
import copy
import json
import re
import runpy
import shutil
import subprocess
import sys
import tempfile
import unittest
import zipfile
from pathlib import Path

import staged
from staged import ROOT, build, translations
import actions
import release
import texts

SCRIPTS = ROOT / "upstream/companions/scripts"
TITLES = sorted(path.parent.name for path in ROOT.glob("games/*/game.json"))
SETTINGS = ("name", "version", "tag", "game_version", "update_number", "font")


def upstream_manifest(title):
    """The layout as the upstream package ships it, without compiling its module."""
    sys.path.insert(0, str(SCRIPTS))
    try:
        level = runpy.run_path(str(SCRIPTS / "make_companion.py"))["level"]
        layout = runpy.run_path(str(ROOT / "upstream/companions/packages" / title / "companion.py"))["panel"]()
    finally:
        sys.path.remove(str(SCRIPTS))
    for each in [layout, *layout.get("layouts", [])]:
        level(each)
    return layout


def adapted(title):
    before = upstream_manifest(title)
    languages = translations.load(ROOT / "games" / title)
    return before, build.adapt(copy.deepcopy(before), staged.game(title), languages)


def pages(manifest):
    return [page["widgets"] for layout in [manifest, *manifest.get("layouts", [])] for page in layout["pages"]]


def banana_native_shows(widget):
    """Banana Native publishes no map view, so both of these are missing or 0 there."""
    need = widget.get("need_bind", "")
    return need != actions.MOVED and not need.startswith("@map_view_")


class GamesTest(unittest.TestCase):
    def test_every_game_has_its_settings_and_sources(self):
        self.assertTrue(TITLES)
        for title in TITLES:
            game = staged.game(title)
            self.assertEqual([key for key in SETTINGS if key not in game], [], title)
            release.parse(game["version"])
            self.assertRegex(game["tag"], r"^[a-z0-9]+(-[a-z0-9]+)*$", title)
            self.assertTrue((ROOT / "upstream/companions/packages" / title / "panel.json").is_file(), title)
        tags = [staged.game(title)["tag"] for title in TITLES]
        self.assertEqual(sorted(tags), sorted(set(tags)))

    def test_every_game_stages_with_its_fixes(self):
        for title in TITLES:
            with tempfile.TemporaryDirectory() as folder:
                work = build.stage(title, Path(folder) / "build")
                self.assertTrue((work / "packages" / title / "upstream_reader.c").is_file(), title)

    def test_every_layout_takes_the_changes_of_the_build(self):
        for title in TITLES:
            _, after = adapted(title)
            self.assertEqual(after["font_atlas"], "module:font-atlas", title)
            for widgets in pages(after):
                for widget in widgets:
                    if widget.get("on_tap"):
                        self.assertIn(widget["on_tap"], after["actions"], title)

    def test_banana_native_reads_the_same_actions_and_buttons(self):
        for title in TITLES:
            before, after = adapted(title)
            for name, action in before["actions"].items():
                self.assertEqual({k: v for k, v in after["actions"][name].items() if k != "argument"},
                                 {k: v for k, v in action.items() if k != "argument"}, f"{title}: {name}")
            for old, new in zip(pages(before), pages(after), strict=True):
                taps = [(w["on_tap"], w["rect"], w.get("payload")) for w in old if w.get("on_tap")]
                seen = [(w["on_tap"], w["rect"], w.get("payload")) for w in new
                        if w.get("on_tap") and banana_native_shows(w)]
                self.assertEqual(seen, taps, title)
                for widget in new:
                    self.assertIn(widget.get("hide_bind", actions.MOVED), (actions.MOVED, *(
                        w.get("hide_bind") for w in old)), title)

    def test_a_game_without_a_translation_keeps_the_texts_of_its_layout(self):
        untranslated = [title for title in TITLES if not translations.load(ROOT / "games" / title)]
        self.assertTrue(untranslated)
        for title in untranslated:
            before, after = adapted(title)
            texts_of = lambda manifest: sorted(w["text"] for widgets in pages(manifest) for w in widgets if w.get("text"))
            self.assertEqual(texts_of(after), texts_of(before), title)

    def test_only_a_translated_game_keeps_the_letters_outside_ascii(self):
        """In English the reader reads its messages as the original does, without marks the font lacks."""
        for title in TITLES:
            translated = bool(translations.load(ROOT / "games" / title))
            with tempfile.TemporaryDirectory() as folder:
                package = build.stage(title, Path(folder) / "build") / "packages" / title
                written = (package / build.reader_name(package)).read_text()
            self.assertEqual('#include "words_utf8.h"' in written, translated, title)

    @unittest.skipUnless(shutil.which("cc"), "needs a C compiler")
    def test_the_font_draws_every_character_of_the_layouts(self):
        for title in TITLES:
            characters = {ord(c) for widgets in pages(upstream_manifest(title))
                          for w in widgets for c in w.get("text", "") if c.strip()}
            with tempfile.TemporaryDirectory() as folder:
                program = staged.compile_test(folder, title, "font_test.c")
                done = subprocess.run([program, *map(str, sorted(characters))], capture_output=True, text=True)
                self.assertEqual(done.stdout, "", f"{title}: characters the font leaves out")

    def test_every_package_carries_the_licences_of_its_code(self):
        notices = {"LICENSE.txt": ROOT / "LICENSE",
                   "LICENSE-banana-native.txt": ROOT / "third_party/banana-native/LICENSE"}
        for title in TITLES:
            with tempfile.TemporaryDirectory() as folder:
                source, target = Path(folder) / "upstream.zip", Path(folder) / "package.zip"
                with zipfile.ZipFile(source, "x") as archive:
                    archive.writestr("package.json", "{}")
                    archive.writestr("dualscreen/manifest.json", json.dumps(upstream_manifest(title)))
                languages = translations.load(ROOT / "games" / title)
                build.rewrite(source, target, staged.game(title), languages)
                with zipfile.ZipFile(target) as package:
                    for name, path in notices.items():
                        self.assertIn(name, package.namelist(), title)
                        self.assertEqual(package.read(name), path.read_bytes(), f"{title}: {name}")

    def test_the_strings_of_the_upstream_readers_are_the_listed_ones(self):
        """A string the original gained may be a text to translate: see lang/, then run tools/texts.py."""
        for title in TITLES:
            listed = texts.listing(title).read_text(encoding="utf-8").splitlines()
            found = texts.literals(title)
            self.assertEqual((sorted(set(found) - set(listed)), sorted(set(listed) - set(found))), ([], []),
                             f"{title}: (new, gone)")

    def test_the_release_workflow_offers_every_game(self):
        workflow = (ROOT / ".github/workflows/release.yml").read_text()
        options = re.search(r"game:\n.*?options: \[([^\]]*)\]", workflow, re.S)[1]
        self.assertEqual(sorted(options.split(", ")), sorted(staged.game(title)["tag"] for title in TITLES))


if __name__ == "__main__":
    unittest.main()
